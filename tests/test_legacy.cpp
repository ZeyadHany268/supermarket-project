// Importing the text files the old console program left behind.

#include "test_framework.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#include "supermarket/Date.hpp"
#include "supermarket/LegacyImport.hpp"
#include "supermarket/Store.hpp"

using supermarket::Date;
using supermarket::ErrorCode;
using supermarket::Store;
namespace fs = std::filesystem;

namespace {

class TemporaryDirectory {
public:
    TemporaryDirectory() {
        static int counter = 0;
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = fs::temp_directory_path() /
                ("supermarket-legacy-" + std::to_string(stamp) + "-" + std::to_string(++counter));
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

// Copies the checked-in fixture folder into a temporary directory.
fs::path copyFixture(const fs::path& destination) {
    fs::create_directories(destination);
    for (const auto& entry : fs::directory_iterator(SUPERMARKET_LEGACY_FIXTURE)) {
        fs::copy_file(entry.path(), destination / entry.path().filename());
    }
    return destination;
}

Date makeDate(int day, int month, int year) {
    Date date;
    date.day = day;
    date.month = month;
    date.year = year;
    return date;
}

bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

}  // namespace

TEST(parses_a_product_line) {
    supermarket::legacy::LegacyProductLine line;
    std::string error;
    CHECK_MSG(supermarket::legacy::parseProductLine(
                  "7 basmati rice rice 10 5 2 2025 5 2 2027 60", line, error),
              error);
    CHECK_EQ(line.code, 7);
    CHECK_EQ(line.name, std::string("basmati rice"));  // spaces recovered from the middle
    CHECK_EQ(line.category, std::string("rice"));
    CHECK_EQ(line.quantity, 10);
    CHECK_EQ(line.productionDate, makeDate(5, 2, 2025));
    CHECK_EQ(line.expirationDate, makeDate(5, 2, 2027));
    CHECK_EQ(line.price, 60.0);
}

TEST(rejects_a_short_product_line) {
    supermarket::legacy::LegacyProductLine line;
    std::string error;
    CHECK(!supermarket::legacy::parseProductLine("1 lentils legumes 40", line, error));
    CHECK(!error.empty());
}

TEST(imports_the_whole_fixture_folder) {
    TemporaryDirectory directory;
    const fs::path source = copyFixture(directory.path() / "legacy");
    Store store;
    supermarket::legacy::ImportReport report;
    const supermarket::Status status = supermarket::legacy::importDirectory(store, source, report);
    CHECK_MSG(status.ok(), status.message());

    CHECK_EQ(report.customersImported, 2);
    CHECK_EQ(report.productsImported, 4);
    CHECK_EQ(report.ordersImported, 2);
    CHECK(report.usedAllProductsFile);
    CHECK(!report.usedCategoryFileFallback);
    CHECK_EQ(report.filesUsed.size(), std::size_t(3));  // all-products, customers, orders
    CHECK(report.filesMissing.empty());
    CHECK_MSG(report.warnings.empty(),
              report.warnings.empty() ? std::string("no warnings") : report.warnings.front());

    CHECK_EQ(store.products().size(), std::size_t(4));
    CHECK_EQ(store.customers().size(), std::size_t(2));
    CHECK_EQ(store.orders().size(), std::size_t(2));
    if (store.products().size() != 4 || store.customers().size() != 2 || store.orders().size() != 2) {
        return;
    }
    CHECK_EQ(store.products()[0].name, std::string("lentils"));
    CHECK_EQ(store.products()[0].category, std::string("legumes"));
    CHECK_EQ(store.products()[0].quantity, 40);
    CHECK_EQ(store.products()[0].price, 25.5);
    CHECK_EQ(store.products()[2].name, std::string("basmati"));
    CHECK_EQ(store.customers()[0].name, std::string("zeyad"));
    CHECK_EQ(store.customers()[0].phone, std::string("01280251155"));
    CHECK_EQ(store.customers()[1].location, std::string("giza"));

    const supermarket::Order& first = store.orders()[0];
    CHECK_EQ(first.id, 2);
    CHECK_EQ(first.customerId, 1);
    CHECK_EQ(first.itemCount(), 2);
    CHECK_EQ(first.total(), 85.5);
    CHECK_EQ(first.lines[0].productName, std::string("lentils"));
    CHECK_EQ(first.lines[1].productName, std::string("basmati"));

    // A name with a space in the order file survives too.
    const supermarket::Order& second = store.orders()[1];
    CHECK_EQ(second.customerId, 2);
    CHECK_EQ(second.lines[0].productName, std::string("tuna fish"));
    CHECK_EQ(second.total(), 12.0);

    // Imported data behaves like data entered in the new program.
    CHECK_EQ(store.nextProductCode(), 5);
    CHECK_EQ(store.nextCustomerId(), 3);
    CHECK_EQ(store.nextOrderId(), 4);
}

TEST(falls_back_to_the_category_file) {
    TemporaryDirectory directory;
    const fs::path source = copyFixture(directory.path() / "legacy");
    fs::remove(source / supermarket::legacy::kAllProductsFile);

    Store store;
    supermarket::legacy::ImportReport report;
    CHECK(supermarket::legacy::importDirectory(store, source, report).ok());
    CHECK(report.usedCategoryFileFallback);
    CHECK(!report.usedAllProductsFile);
    CHECK_EQ(report.productsImported, 4);
    CHECK_EQ(store.products()[3].name, std::string("tuna"));
    CHECK_EQ(report.filesMissing.size(), std::size_t(1));
}

TEST(handles_windows_line_endings_and_a_bom) {
    TemporaryDirectory directory;
    const fs::path source = directory.path() / "legacy";
    fs::create_directories(source);
    writeFile(source / supermarket::legacy::kAllProductsFile,
              "\xEF\xBB\xBF" "1 lentils legumes 40 1 1 2025 30 12 2025 25.5\r\n"
              "2 rice rice 5 1 1 2025 1 1 2026 10\r\n");
    writeFile(source / supermarket::legacy::kCustomerFile, "1 zeyad 01280251155 cairo\r\n");

    Store store;
    supermarket::legacy::ImportReport report;
    CHECK(supermarket::legacy::importDirectory(store, source, report).ok());
    CHECK_EQ(report.productsImported, 2);
    CHECK_EQ(store.products().size(), std::size_t(2));
    if (store.products().size() != 2) return;
    CHECK_EQ(store.products()[0].name, std::string("lentils"));
    CHECK_EQ(store.products()[0].expirationDate, makeDate(30, 12, 2025));
    CHECK_EQ(report.customersImported, 1);
}

TEST(skips_a_broken_line_and_says_so) {
    TemporaryDirectory directory;
    const fs::path source = directory.path() / "legacy";
    fs::create_directories(source);
    writeFile(source / supermarket::legacy::kAllProductsFile,
              "1 lentils legumes 40 1 1 2025 30 12 2025 25.5\n"
              "this line is nonsense\n"
              "2 rice rice 5 1 1 2025 1 1 2026 10\n");

    Store store;
    supermarket::legacy::ImportReport report;
    CHECK(supermarket::legacy::importDirectory(store, source, report).ok());
    CHECK_EQ(report.productsImported, 2);
    CHECK_EQ(report.warnings.size(), std::size_t(1));
    CHECK(contains(report.warnings[0], "line 2"));
}

TEST(renumbers_duplicate_product_codes) {
    TemporaryDirectory directory;
    const fs::path source = directory.path() / "legacy";
    fs::create_directories(source);
    writeFile(source / supermarket::legacy::kAllProductsFile,
              "1 lentils legumes 40 1 1 2025 30 12 2025 25.5\n"
              "1 rice rice 5 1 1 2025 1 1 2026 10\n");

    Store store;
    supermarket::legacy::ImportReport report;
    CHECK(supermarket::legacy::importDirectory(store, source, report).ok());
    CHECK_EQ(report.productsImported, 2);
    CHECK_EQ(store.products()[0].code, 1);
    CHECK_EQ(store.products()[1].code, 2);
    CHECK(!report.warnings.empty());
}

TEST(warns_about_an_unknown_category_but_keeps_the_product) {
    TemporaryDirectory directory;
    const fs::path source = directory.path() / "legacy";
    fs::create_directories(source);
    writeFile(source / supermarket::legacy::kAllProductsFile,
              "1 soap misc 5 1 1 2025 1 1 2026 10\n");

    Store store;
    supermarket::legacy::ImportReport report;
    CHECK(supermarket::legacy::importDirectory(store, source, report).ok());
    CHECK_EQ(report.productsImported, 1);
    CHECK_EQ(store.products()[0].category, std::string("misc"));
    CHECK_EQ(report.warnings.size(), std::size_t(1));
    CHECK(contains(report.warnings[0], "misc"));
}

TEST(warns_when_a_saved_order_total_disagrees) {
    TemporaryDirectory directory;
    const fs::path source = directory.path() / "legacy";
    fs::create_directories(source);
    writeFile(source / supermarket::legacy::kAllProductsFile,
              "1 lentils legumes 40 1 1 2025 30 12 2025 25.5\n");
    writeFile(source / supermarket::legacy::kCustomerFile, "1 zeyad 01280251155 cairo\n");
    writeFile(source / supermarket::legacy::kOrdersFile,
              "1 2 1 999 1 lentils 1 1 2025 30 12 2025 25.5 2 \n");

    Store store;
    supermarket::legacy::ImportReport report;
    CHECK(supermarket::legacy::importDirectory(store, source, report).ok());
    CHECK_EQ(store.orders()[0].total(), 51.0);  // recalculated from the lines
    bool found = false;
    for (const std::string& warning : report.warnings) {
        if (contains(warning, "add up to")) found = true;
    }
    CHECK(found);
}

TEST(keeps_an_order_for_an_unknown_customer) {
    TemporaryDirectory directory;
    const fs::path source = directory.path() / "legacy";
    fs::create_directories(source);
    writeFile(source / supermarket::legacy::kAllProductsFile,
              "1 lentils legumes 40 1 1 2025 30 12 2025 25.5\n");
    writeFile(source / supermarket::legacy::kCustomerFile, "1 zeyad 01280251155 cairo\n");
    writeFile(source / supermarket::legacy::kOrdersFile,
              "9 4 1 25.5 1 lentils 1 1 2025 30 12 2025 25.5 1 \n");

    Store store;
    supermarket::legacy::ImportReport report;
    CHECK(supermarket::legacy::importDirectory(store, source, report).ok());
    CHECK_EQ(store.orders().size(), std::size_t(1));
    CHECK_EQ(store.orders()[0].customerId, 9);
    CHECK(!report.warnings.empty());
}

TEST(missing_folder_is_an_error_and_changes_nothing) {
    Store store;
    supermarket::ProductInput input;
    input.name = "keep";
    input.category = "legumes";
    input.productionDate = makeDate(1, 1, 2025);
    input.expirationDate = makeDate(1, 1, 2026);
    input.price = 1.0;
    input.quantity = 1;
    store.addProduct(input);

    supermarket::legacy::ImportReport report;
    const supermarket::Status status =
        supermarket::legacy::importDirectory(store, "/definitely/not/here", report);
    CHECK_EQ(status.code(), ErrorCode::StorageError);
    CHECK_EQ(store.products().size(), std::size_t(1));
    CHECK_EQ(store.products()[0].name, std::string("keep"));
}

TEST(empty_folder_is_an_error) {
    TemporaryDirectory directory;
    Store store;
    supermarket::legacy::ImportReport report;
    const supermarket::Status status =
        supermarket::legacy::importDirectory(store, directory.path(), report);
    CHECK_EQ(status.code(), ErrorCode::StorageError);
    CHECK(store.isEmpty());
}

int main() { return testing::runAll("legacy"); }
