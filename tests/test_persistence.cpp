// Saving and loading: schema version, atomic writes, corruption recovery and
// the round trip that keeps data intact between runs.

#include "test_framework.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "supermarket/Date.hpp"
#include "supermarket/Persistence.hpp"
#include "supermarket/Store.hpp"

using supermarket::Date;
using supermarket::ErrorCode;
using supermarket::ProductInput;
using supermarket::Store;

namespace fs = std::filesystem;

namespace {

Date makeDate(int day, int month, int year) {
    Date date;
    date.day = day;
    date.month = month;
    date.year = year;
    return date;
}

// A directory that removes itself, so a failed test leaves nothing behind.
class TemporaryDirectory {
public:
    TemporaryDirectory() {
        static int counter = 0;
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = fs::temp_directory_path() /
                ("supermarket-test-" + std::to_string(stamp) + "-" + std::to_string(++counter));
        fs::create_directories(path_);
    }
    ~TemporaryDirectory() {
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }
    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

void writeFile(const fs::path& path, const std::string& content) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output << content;
}

std::string readFile(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

ProductInput makeInput(const std::string& name, const std::string& category, double price, int quantity) {
    ProductInput input;
    input.name = name;
    input.category = category;
    input.price = price;
    input.quantity = quantity;
    input.productionDate = makeDate(1, 1, 2025);
    input.expirationDate = makeDate(1, 1, 2027);
    return input;
}

Store makeStore() {
    Store store;
    const int lentils = store.addProduct(makeInput("lentils", "legumes", 25.5, 40)).value();
    store.addProduct(makeInput("basmati rice", "rice", 60.0, 10));
    const int customer = store.registerCustomer("zeyad", "+201280251155", "cairo").value();
    store.createOrder(customer, {{lentils, 2}});
    return store;
}

}  // namespace

TEST(save_then_load_keeps_everything) {
    TemporaryDirectory directory;
    const fs::path file = directory.path() / "store.json";
    const Store original = makeStore();

    CHECK(supermarket::persistence::save(original, file).ok());
    CHECK(fs::exists(file));
    // No temporary file is left behind.
    CHECK(!fs::exists(file.string() + ".tmp"));

    Store loaded;
    const supermarket::persistence::LoadOutcome outcome = supermarket::persistence::load(loaded, file);
    CHECK(outcome.status.ok());
    CHECK(!outcome.fileMissing);
    CHECK(!outcome.recovered);

    CHECK_EQ(loaded.products().size(), original.products().size());
    CHECK_EQ(loaded.customers().size(), original.customers().size());
    CHECK_EQ(loaded.orders().size(), original.orders().size());
    CHECK_EQ(loaded.products()[1].name, std::string("basmati rice"));  // spaces survive
    CHECK_EQ(loaded.products()[0].price, 25.5);
    CHECK_EQ(loaded.products()[0].expirationDate, makeDate(1, 1, 2027));
    CHECK_EQ(loaded.customers()[0].phone, std::string("+201280251155"));
    CHECK_EQ(loaded.orders()[0].total(), 51.0);
    CHECK_EQ(loaded.orders()[0].lines[0].productName, std::string("lentils"));
    // Saving again produces the same bytes, so the format is stable.
    CHECK_EQ(supermarket::persistence::toJson(loaded), supermarket::persistence::toJson(original));
}

TEST(missing_file_is_not_an_error) {
    TemporaryDirectory directory;
    Store store;
    const supermarket::persistence::LoadOutcome outcome =
        supermarket::persistence::load(store, directory.path() / "store.json");
    CHECK(outcome.status.ok());
    CHECK(outcome.fileMissing);
    CHECK(store.isEmpty());
}

TEST(corrupt_file_is_moved_aside_not_overwritten) {
    TemporaryDirectory directory;
    const fs::path file = directory.path() / "store.json";
    writeFile(file, "{ this is not json");

    Store store;
    const supermarket::persistence::LoadOutcome outcome = supermarket::persistence::load(store, file);
    CHECK(outcome.status.ok());
    CHECK(outcome.recovered);
    CHECK(!outcome.recoveredPath.empty());
    CHECK(fs::exists(outcome.recoveredPath));
    CHECK(!fs::exists(file));
    CHECK(store.isEmpty());
    CHECK_EQ(readFile(outcome.recoveredPath), std::string("{ this is not json"));

    // The new save does not destroy the recovered file.
    CHECK(supermarket::persistence::save(store, file).ok());
    CHECK_EQ(readFile(outcome.recoveredPath), std::string("{ this is not json"));
}

TEST(truncated_file_is_recovered) {
    TemporaryDirectory directory;
    const fs::path file = directory.path() / "store.json";
    const std::string complete = supermarket::persistence::toJson(makeStore());
    writeFile(file, complete.substr(0, complete.size() / 2));

    Store store;
    const supermarket::persistence::LoadOutcome outcome = supermarket::persistence::load(store, file);
    CHECK(outcome.status.ok());
    CHECK(outcome.recovered);
}

TEST(empty_file_is_recovered) {
    TemporaryDirectory directory;
    const fs::path file = directory.path() / "store.json";
    writeFile(file, "");
    Store store;
    const supermarket::persistence::LoadOutcome outcome = supermarket::persistence::load(store, file);
    CHECK(outcome.status.ok());
    CHECK(outcome.recovered);
}

TEST(schema_version_is_checked) {
    Store store;
    CHECK_EQ(supermarket::persistence::fromJson(store, "{}").code(), ErrorCode::ParseError);
    CHECK_EQ(supermarket::persistence::fromJson(store, "{\"schemaVersion\": 0}").code(),
             ErrorCode::ParseError);
    CHECK_EQ(supermarket::persistence::fromJson(store, "{\"schemaVersion\": 99}").code(),
             ErrorCode::ParseError);
    CHECK(supermarket::persistence::fromJson(store, "{\"schemaVersion\": 1}").ok());
    CHECK(store.isEmpty());
}

TEST(incomplete_records_are_rejected) {
    Store store;
    const std::string missingName =
        "{\"schemaVersion\": 1, \"products\": [{\"code\": 1, \"category\": \"legumes\","
        " \"productionDate\": {\"day\": 1, \"month\": 1, \"year\": 2025},"
        " \"expirationDate\": {\"day\": 1, \"month\": 1, \"year\": 2026},"
        " \"price\": 1, \"quantity\": 1}]}";
    CHECK_EQ(supermarket::persistence::fromJson(store, missingName).code(), ErrorCode::ParseError);

    const std::string duplicate =
        "{\"schemaVersion\": 1, \"products\": ["
        "{\"code\": 1, \"name\": \"a\", \"category\": \"legumes\","
        " \"productionDate\": {\"day\": 1, \"month\": 1, \"year\": 2025},"
        " \"expirationDate\": {\"day\": 1, \"month\": 1, \"year\": 2026}, \"price\": 1, \"quantity\": 1},"
        "{\"code\": 1, \"name\": \"b\", \"category\": \"legumes\","
        " \"productionDate\": {\"day\": 1, \"month\": 1, \"year\": 2025},"
        " \"expirationDate\": {\"day\": 1, \"month\": 1, \"year\": 2026}, \"price\": 1, \"quantity\": 1}]}";
    CHECK_EQ(supermarket::persistence::fromJson(store, duplicate).code(), ErrorCode::DuplicateCode);
    CHECK(store.isEmpty());
}

TEST(save_creates_the_directory) {
    TemporaryDirectory directory;
    const fs::path nested = directory.path() / "deep" / "er" / "store.json";
    Store store = makeStore();
    CHECK(supermarket::persistence::save(store, nested).ok());
    CHECK(fs::exists(nested));
}

TEST(an_empty_store_round_trips) {
    TemporaryDirectory directory;
    const fs::path file = directory.path() / "store.json";
    Store store;
    CHECK(supermarket::persistence::save(store, file).ok());
    Store loaded;
    CHECK(supermarket::persistence::load(loaded, file).status.ok());
    CHECK(loaded.isEmpty());
}

TEST(ids_continue_after_a_reload) {
    TemporaryDirectory directory;
    const fs::path file = directory.path() / "store.json";
    Store store = makeStore();
    CHECK(supermarket::persistence::save(store, file).ok());

    Store loaded;
    CHECK(supermarket::persistence::load(loaded, file).status.ok());
    CHECK_EQ(loaded.nextProductCode(), 3);
    CHECK_EQ(loaded.nextCustomerId(), 2);
    CHECK_EQ(loaded.nextOrderId(), 2);

    const int customer = loaded.customers()[0].id;
    const int next = loaded.createOrder(customer, {{loaded.products()[1].code, 1}}).value();
    CHECK_EQ(next, 2);  // no collision with the order that came back from disk
}

int main() { return testing::runAll("persistence"); }
