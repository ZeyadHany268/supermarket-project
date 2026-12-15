// End to end check of the command line front end: it is driven with scripted
// input and the output plus the saved file are inspected. This is what shows
// the refactor still behaves like the original console program.

#include "test_framework.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

class TemporaryDirectory {
public:
    TemporaryDirectory() {
        static int counter = 0;
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = fs::temp_directory_path() /
                ("supermarket-cli-" + std::to_string(stamp) + "-" + std::to_string(++counter));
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

bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

struct Run {
    std::string output;
    int status = -1;
};

// Feeds `script` to the CLI as its standard input and returns what it printed.
Run runCli(const fs::path& dataDirectory, const std::string& script,
           const std::vector<std::string>& extraArguments = {}) {
    const fs::path scripts = dataDirectory / "scripts";
    fs::create_directories(scripts);
    static int counter = 0;
    const fs::path scriptPath = scripts / ("input-" + std::to_string(++counter) + ".txt");
    const fs::path outputPath = scripts / ("output-" + std::to_string(counter) + ".txt");
    writeFile(scriptPath, script);

    std::string command = std::string("\"") + SUPERMARKET_CLI + "\" --data-dir \"" +
                          dataDirectory.string() + "\" --no-pause";
    for (const std::string& argument : extraArguments) command += " " + argument;
    command += " < \"" + scriptPath.string() + "\" > \"" + outputPath.string() + "\" 2>&1";

    Run run;
    const int raw = std::system(command.c_str());
    run.status = raw;
    run.output = readFile(outputPath);
    return run;
}

// Admin logs in, adds two products, leaves; then a customer registers and logs out.
const char* kStockScript =
    "1\n"          // Admin Login
    "admin\n"
    "1234\n"
    "2\n"          // Add New Product
    "1\n"          // Legumes
    "lentils\n"
    "25.5\n"
    "40\n"
    "1\n1\n2025\n"  // production date
    "30\n12\n2025\n"  // expiration date
    "2\n"          // Add New Product
    "3\n"          // Fish (any category)
    "basmati\n"
    "60\n"
    "10\n"
    "5\n2\n2025\n"
    "5\n2\n2027\n"
    "14\n"         // Exit to Main Menu
    "Y\n"
    "3\n"          // Register as a New Customer
    "zeyad\n"
    "cairo\n"
    "+201280251155\n"
    "13\n"         // Logout
    "Y\n"
    "4\n"          // Exit System
    "Y\n";

}  // namespace

#ifdef _WIN32

int main() {
    std::cout << "== cli: skipped on Windows (needs a POSIX shell for redirection)\n";
    return 0;
}

#else

TEST(adds_products_and_registers_a_customer) {
    TemporaryDirectory directory;
    const Run run = runCli(directory.path(), kStockScript);
    CHECK_EQ(run.status, 0);
    CHECK_MSG(contains(run.output, "Login successful! Welcome, Admin!"), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Product added successfully! (Code: 1)"), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Product added successfully! (Code: 2)"), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Registration successful!"), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Your Customer ID is: 1"), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Thank you for using the Online Supermarket!"), run.output.substr(0, 400));

    const std::string saved = readFile(directory.path() / "store.json");
    CHECK_MSG(contains(saved, "\"lentils\""), saved.substr(0, 300));
    CHECK_MSG(contains(saved, "\"basmati\""), saved.substr(0, 300));
    CHECK_MSG(contains(saved, "\"zeyad\""), saved.substr(0, 300));
    CHECK(contains(saved, "\"schemaVersion\": 1"));
}

TEST(orders_are_created_and_survive_a_restart) {
    TemporaryDirectory directory;
    CHECK_EQ(runCli(directory.path(), kStockScript).status, 0);

    // Second run: log in as the customer, order two lentils, look at the order.
    const char* orderScript =
        "2\n"      // Customer Login
        "1\n"
        "zeyad\n"
        "6\n"      // Create a New Order
        "1\n"      // product code 1
        "2\n"      // quantity
        "0\n"      // finish
        "7\n"      // View My Orders
        "13\n"     // Logout
        "Y\n"
        "4\n"      // Exit
        "Y\n";
    const Run run = runCli(directory.path(), orderScript);
    CHECK_EQ(run.status, 0);
    CHECK_MSG(contains(run.output, "Login Successful!"), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Your order has been successfully recieved"), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Order Details (ID: 1)"), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "The Total Price is: 51.00"), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Total Price: 51.00 EGP"), run.output.substr(0, 400));

    const std::string saved = readFile(directory.path() / "store.json");
    CHECK_MSG(contains(saved, "\"total\": 51"), saved.substr(0, 600));
    CHECK_MSG(contains(saved, "\"quantity\": 38"), saved.substr(0, 900));  // 40 - 2

    // Third run: the stock and the order are still there after a restart.
    const char* reportScript =
        "1\n"      // Admin Login
        "admin\n"
        "1234\n"
        "6\n"      // Sales Report
        "9\n"      // Low stock products
        "5\n"      // threshold
        "14\n"
        "Y\n"
        "4\n"
        "Y\n";
    const Run report = runCli(directory.path(), reportScript);
    CHECK_EQ(report.status, 0);
    CHECK_MSG(contains(report.output, "Total Revenue : 51.00 EGP"), report.output.substr(0, 600));
    CHECK_MSG(contains(report.output, "Total Products Sold: 2"), report.output.substr(0, 600));
    CHECK_MSG(contains(report.output, "No products have stock below 5."), report.output.substr(0, 600));
}

TEST(rejects_bad_input_without_crashing) {
    TemporaryDirectory directory;
    const char* script =
        "9\n"        // not a menu option
        "abc\n"      // not a number
        "1\n"        // Admin Login
        "admin\n"
        "wrong\n"    // bad password
        "2\n"        // Customer Login
        "1\n"
        "nobody\n"
        "1\n"
        "nobody\n"
        "1\n"
        "nobody\n"
        "4\n"        // Exit
        "Y\n";
    const Run run = runCli(directory.path(), script);
    CHECK_EQ(run.status, 0);
    CHECK_MSG(contains(run.output, "Invalid input! Please enter a whole number."), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Login failed! Incorrect username or password."), run.output.substr(0, 400));
    CHECK_MSG(contains(run.output, "Attempts remaining: 2"), run.output.substr(0, 800));
    CHECK_MSG(contains(run.output, "Maximum login attempts reached."), run.output.substr(0, 900));
}

TEST(refuses_an_order_beyond_the_stock) {
    TemporaryDirectory directory;
    CHECK_EQ(runCli(directory.path(), kStockScript).status, 0);
    const char* script =
        "2\n1\nzeyad\n"
        "6\n"        // create order
        "1\n"        // lentils
        "999\n"      // more than the 40 in stock
        "0\n"        // give up
        "13\nY\n4\nY\n";
    const Run run = runCli(directory.path(), script);
    CHECK_EQ(run.status, 0);
    CHECK_MSG(contains(run.output, "Not enough quantity available! Only 40 available."),
              run.output.substr(0, 600));
    CHECK_MSG(contains(run.output, "No products were chosen, so no order was created."),
              run.output.substr(0, 600));
    const std::string saved = readFile(directory.path() / "store.json");
    CHECK(contains(saved, "\"orders\": []"));
}

TEST(a_corrupt_save_file_is_kept_and_reported) {
    TemporaryDirectory directory;
    writeFile(directory.path() / "store.json", "{not json at all");
    const Run run = runCli(directory.path(), "4\nY\n");
    CHECK_EQ(run.status, 0);
    CHECK_MSG(contains(run.output, "could not be read"), run.output.substr(0, 400));

    bool recovered = false;
    for (const auto& entry : fs::directory_iterator(directory.path())) {
        if (contains(entry.path().filename().string(), ".corrupt-")) recovered = true;
    }
    CHECK(recovered);
}

TEST(imports_the_old_text_files) {
    TemporaryDirectory directory;
    const fs::path legacy = directory.path() / "legacy";
    fs::create_directories(legacy);
    writeFile(legacy / "custmerdatafile.txt", "1 zeyad 01280251155 cairo\n");
    writeFile(legacy / "allproductsdatawithoutcategory.txt",
              "1 lentils legumes 40 1 1 2025 30 12 2025 25.5\n");
    writeFile(legacy / "ordersdatafile.txt",
              "1 2 1 51 1 lentils 1 1 2025 30 12 2025 25.5 2 \n");

    const Run run = runCli(directory.path(), "", {"--import-legacy", "\"" + legacy.string() + "\""});
    CHECK_EQ(run.status, 0);
    CHECK_MSG(contains(run.output, "Imported 1 customers, 1 products and 1 orders"),
              run.output.substr(0, 400));

    const std::string saved = readFile(directory.path() / "store.json");
    CHECK_MSG(contains(saved, "\"lentils\""), saved.substr(0, 400));
    CHECK_MSG(contains(saved, "\"total\": 51"), saved.substr(0, 800));
}

int main() { return testing::runAll("cli"); }

#endif
