#include "supermarket/LegacyImport.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace supermarket {
namespace legacy {
namespace {

namespace fs = std::filesystem;

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    auto isSpace = [](char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
    };
    while (begin < end && isSpace(text[begin])) ++begin;
    while (end > begin && isSpace(text[end - 1])) --end;
    return text.substr(begin, end - begin);
}

std::vector<std::string> splitWords(const std::string& line) {
    std::vector<std::string> words;
    std::istringstream stream(line);
    std::string word;
    while (stream >> word) words.push_back(word);
    return words;
}

bool toInt(const std::string& text, int& out) {
    if (text.empty()) return false;
    char* end = nullptr;
    const long value = std::strtol(text.c_str(), &end, 10);
    if (end == nullptr || *end != '\0') return false;
    if (value < -2000000000L || value > 2000000000L) return false;
    out = static_cast<int>(value);
    return true;
}

bool toDouble(const std::string& text, double& out) {
    if (text.empty()) return false;
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (end == nullptr || *end != '\0') return false;
    if (!std::isfinite(value)) return false;
    out = value;
    return true;
}

Date dateOf(const std::string& day, const std::string& month, const std::string& year) {
    Date date;
    int d = 0, m = 0, y = 0;
    if (toInt(day, d)) date.day = d;
    if (toInt(month, m)) date.month = m;
    if (toInt(year, y)) date.year = y;
    return date;
}

std::vector<std::string> readLines(const fs::path& file, std::string& error) {
    std::vector<std::string> lines;
    std::ifstream input(file, std::ios::binary);
    if (!input) {
        error = "Could not open " + file.string();
        return lines;
    }
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (lines.empty() && line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);  // UTF-8 BOM from a Windows editor
        }
        lines.push_back(line);
    }
    return lines;
}

std::string joinRange(const std::vector<std::string>& words, std::size_t begin, std::size_t end) {
    std::string joined;
    for (std::size_t i = begin; i < end; ++i) {
        if (!joined.empty()) joined.push_back(' ');
        joined += words[i];
    }
    return joined;
}

}  // namespace

bool parseProductLine(const std::string& line, LegacyProductLine& out, std::string& error) {
    const std::vector<std::string> words = splitWords(line);
    // code, name..., category, quantity, prodD, prodM, prodY, expD, expM, expY, price
    if (words.size() < 11) {
        error = "expected at least 11 fields";
        return false;
    }
    // After the name come nine fixed fields: category, quantity, six date
    // numbers and the price.
    const std::size_t nameEnd = words.size() - 9;
    LegacyProductLine parsed;
    if (!toInt(words[0], parsed.code)) {
        error = "product code is not a number";
        return false;
    }
    parsed.name = joinRange(words, 1, nameEnd);
    parsed.category = words[nameEnd];
    if (!toInt(words[nameEnd + 1], parsed.quantity)) {
        error = "quantity is not a number";
        return false;
    }
    parsed.productionDate = dateOf(words[nameEnd + 2], words[nameEnd + 3], words[nameEnd + 4]);
    parsed.expirationDate = dateOf(words[nameEnd + 5], words[nameEnd + 6], words[nameEnd + 7]);
    if (!toDouble(words[nameEnd + 8], parsed.price)) {
        error = "price is not a number";
        return false;
    }
    out = parsed;
    return true;
}

namespace {

struct LegacyOrderLine {
    int code = 0;
    std::string name;
    Date productionDate;
    Date expirationDate;
    double price = 0.0;
    int quantity = 0;
};

struct LegacyOrder {
    int customerId = 0;
    int orderId = 0;
    int productCount = 0;
    double storedTotal = 0.0;
    std::vector<LegacyOrderLine> lines;
};

bool parseOrderLine(const std::string& line, LegacyOrder& out, std::string& error) {
    const std::vector<std::string> words = splitWords(line);
    if (words.size() < 4) {
        error = "order line has fewer than 4 fields";
        return false;
    }
    LegacyOrder parsed;
    if (!toInt(words[0], parsed.customerId) || !toInt(words[1], parsed.orderId) ||
        !toInt(words[2], parsed.productCount) || !toDouble(words[3], parsed.storedTotal)) {
        error = "order header is not numeric";
        return false;
    }
    if (parsed.productCount < 0) {
        error = "order has a negative product count";
        return false;
    }

    std::size_t position = 4;
    for (int index = 0; index < parsed.productCount; ++index) {
        const std::size_t remainingItems = static_cast<std::size_t>(parsed.productCount - index);
        const std::size_t remainingWords = words.size() - position;
        // This item needs a code and 8 fixed fields; every item still to come
        // needs at least 10 words (code, one word of name, 8 fixed fields).
        // Whatever is left over is the name, which the old writer could not
        // produce with a space in it but a hand-edited file can.
        const std::size_t fixedFields = 9;
        const std::size_t laterItemsMinimum = 10 * (remainingItems - 1);
        if (remainingWords < fixedFields + laterItemsMinimum + 1) {
            error = "order ends before all of its items were read";
            return false;
        }
        const std::size_t nameLength = remainingWords - fixedFields - laterItemsMinimum;
        LegacyOrderLine item;
        if (!toInt(words[position], item.code)) {
            error = "order item code is not a number";
            return false;
        }
        item.name = joinRange(words, position + 1, position + 1 + nameLength);
        const std::size_t base = position + 1 + nameLength;
        item.productionDate = dateOf(words[base], words[base + 1], words[base + 2]);
        item.expirationDate = dateOf(words[base + 3], words[base + 4], words[base + 5]);
        if (!toDouble(words[base + 6], item.price)) {
            error = "order item price is not a number";
            return false;
        }
        if (!toInt(words[base + 7], item.quantity)) {
            error = "order item quantity is not a number";
            return false;
        }
        parsed.lines.push_back(item);
        position = base + 8;
    }
    out = parsed;
    return true;
}

struct CustomerRecord {
    int id = 0;
    std::string name;
    std::string phone;
    std::string location;
};

bool parseCustomerLine(const std::string& line, CustomerRecord& out, std::string& error) {
    const std::vector<std::string> words = splitWords(line);
    // id, name..., phone, location
    if (words.size() < 4) {
        error = "expected at least 4 fields";
        return false;
    }
    CustomerRecord parsed;
    if (!toInt(words[0], parsed.id)) {
        error = "customer id is not a number";
        return false;
    }
    parsed.location = words.back();
    parsed.phone = words[words.size() - 2];
    parsed.name = joinRange(words, 1, words.size() - 2);
    out = parsed;
    return true;
}

}  // namespace

Status importDirectory(Store& store, const std::filesystem::path& dir, ImportReport& report) {
    report = ImportReport{};
    std::error_code ignored;
    if (!fs::exists(dir, ignored) || !fs::is_directory(dir, ignored)) {
        return Status::failure(ErrorCode::StorageError,
                               "Legacy data folder not found: " + dir.string());
    }

    std::vector<LegacyProductLine> products;
    std::set<int> productCodes;

    // --- products: the all-products file is what the old program used --------
    const fs::path allProductsPath = dir / kAllProductsFile;
    if (fs::exists(allProductsPath, ignored)) {
        std::string readError;
        const std::vector<std::string> lines = readLines(allProductsPath, readError);
        if (!readError.empty()) {
            return Status::failure(ErrorCode::StorageError, readError);
        }
        report.filesUsed.push_back(allProductsPath.string());
        for (std::size_t index = 0; index < lines.size(); ++index) {
            if (trim(lines[index]).empty()) continue;
            LegacyProductLine parsed;
            std::string error;
            if (!parseProductLine(lines[index], parsed, error)) {
                report.warnings.push_back("Skipped a line in " + allProductsPath.filename().string() +
                                          " (line " + std::to_string(index + 1) + "): " + error + ".");
                continue;
            }
            products.push_back(parsed);
            productCodes.insert(parsed.code);
        }
        report.usedAllProductsFile = !products.empty();
    } else {
        report.filesMissing.push_back(allProductsPath.string());
    }

    // --- products fallback: the per-category blocks --------------------------
    if (!report.usedAllProductsFile) {
        const fs::path categoryPath = dir / kCategoryFile;
        if (fs::exists(categoryPath, ignored)) {
            std::string readError;
            const std::vector<std::string> lines = readLines(categoryPath, readError);
            if (!readError.empty()) {
                return Status::failure(ErrorCode::StorageError, readError);
            }
            report.filesUsed.push_back(categoryPath.string());
            for (const std::string& line : lines) {
                if (trim(line).empty()) continue;
                LegacyProductLine parsed;
                std::string error;
                if (!parseProductLine(line, parsed, error)) {
                    continue;  // this is a category header line
                }
                if (productCodes.count(parsed.code) != 0) continue;  // same product twice
                products.push_back(parsed);
                productCodes.insert(parsed.code);
            }
            report.usedCategoryFileFallback = !products.empty();
        } else {
            report.filesMissing.push_back(categoryPath.string());
        }
    }

    // --- customers ----------------------------------------------------------
    std::vector<CustomerRecord> customerRecords;
    const fs::path customerPath = dir / kCustomerFile;
    if (fs::exists(customerPath, ignored)) {
        std::string readError;
        const std::vector<std::string> lines = readLines(customerPath, readError);
        if (!readError.empty()) {
            return Status::failure(ErrorCode::StorageError, readError);
        }
        report.filesUsed.push_back(customerPath.string());
        for (std::size_t index = 0; index < lines.size(); ++index) {
            if (trim(lines[index]).empty()) continue;
            CustomerRecord parsed;
            std::string error;
            if (!parseCustomerLine(lines[index], parsed, error)) {
                report.warnings.push_back("Skipped a line in " + customerPath.filename().string() +
                                          " (line " + std::to_string(index + 1) + "): " + error + ".");
                continue;
            }
            if (parsed.id == 0) continue;  // the old program used 0 for "empty slot"
            customerRecords.push_back(parsed);
        }
    } else {
        report.filesMissing.push_back(customerPath.string());
    }

    // --- orders -------------------------------------------------------------
    std::vector<LegacyOrder> orderRecords;
    const fs::path orderPath = dir / kOrdersFile;
    if (fs::exists(orderPath, ignored)) {
        std::string readError;
        const std::vector<std::string> lines = readLines(orderPath, readError);
        if (!readError.empty()) {
            return Status::failure(ErrorCode::StorageError, readError);
        }
        report.filesUsed.push_back(orderPath.string());
        for (std::size_t index = 0; index < lines.size(); ++index) {
            if (trim(lines[index]).empty()) continue;
            LegacyOrder parsed;
            std::string error;
            if (!parseOrderLine(lines[index], parsed, error)) {
                report.warnings.push_back("Skipped a line in " + orderPath.filename().string() +
                                          " (line " + std::to_string(index + 1) + "): " + error + ".");
                continue;
            }
            orderRecords.push_back(parsed);
        }
    } else {
        report.filesMissing.push_back(orderPath.string());
    }

    if (report.filesUsed.empty()) {
        return Status::failure(ErrorCode::StorageError,
                               "No legacy data files found in " + dir.string() + ".");
    }

    // --- assign stable identifiers ------------------------------------------
    // Products keep their old codes when those are usable; otherwise they are
    // renumbered in file order and order lines are remapped through the table.
    std::map<int, int> productCodeMap;
    std::vector<Product> newProducts;
    std::set<int> usedCodes;
    int nextCode = 1;
    for (const LegacyProductLine& source : products) {
        int code = source.code;
        if (code <= 0 || usedCodes.count(code) != 0) {
            while (usedCodes.count(nextCode) != 0) ++nextCode;
            code = nextCode;
            report.warnings.push_back("Product '" + source.name + "' had code " +
                                      std::to_string(source.code) + "; renumbered to " +
                                      std::to_string(code) + ".");
        }
        usedCodes.insert(code);
        productCodeMap[source.code] = code;

        Product item;
        item.code = code;
        item.name = source.name;
        item.category = source.category;
        item.productionDate = source.productionDate;
        item.expirationDate = source.expirationDate;
        item.price = source.price;
        item.quantity = source.quantity;
        if (!isValidDate(item.productionDate) || !isValidDate(item.expirationDate)) {
            report.warnings.push_back("Product '" + item.name +
                                      "' has an invalid date; it was kept and left out of the "
                                      "expiry report.");
        }
        if (!Store::isKnownCategory(item.category)) {
            report.warnings.push_back("Product '" + item.name + "' has category '" + item.category +
                                      "', which is not one of the eight known categories. It was "
                                      "kept and will not appear under a category.");
        }
        newProducts.push_back(item);
    }

    std::map<int, int> customerIdMap;
    std::vector<Customer> newCustomers;
    std::set<int> usedCustomerIds;
    int nextCustomerId = 1;
    for (const CustomerRecord& source : customerRecords) {
        int id = source.id;
        if (id <= 0 || usedCustomerIds.count(id) != 0) {
            while (usedCustomerIds.count(nextCustomerId) != 0) ++nextCustomerId;
            id = nextCustomerId;
            report.warnings.push_back("Customer '" + source.name + "' had id " +
                                      std::to_string(source.id) + "; renumbered to " +
                                      std::to_string(id) + ".");
        }
        usedCustomerIds.insert(id);
        customerIdMap[source.id] = id;
        Customer item;
        item.id = id;
        item.name = source.name;
        item.phone = source.phone;
        item.location = source.location;
        newCustomers.push_back(item);
    }

    std::vector<Order> newOrders;
    std::set<int> usedOrderIds;
    int nextOrderId = 1;
    for (const LegacyOrder& source : orderRecords) {
        Order order;
        int id = source.orderId;
        if (id <= 0 || usedOrderIds.count(id) != 0) {
            while (usedOrderIds.count(nextOrderId) != 0) ++nextOrderId;
            id = nextOrderId;
            report.warnings.push_back("Order for customer " + std::to_string(source.customerId) +
                                      " had id " + std::to_string(source.orderId) +
                                      "; renumbered to " + std::to_string(id) + ".");
        }
        usedOrderIds.insert(id);
        order.id = id;

        const auto customerIt = customerIdMap.find(source.customerId);
        if (customerIt == customerIdMap.end()) {
            order.customerId = source.customerId;
            report.warnings.push_back("Order " + std::to_string(id) + " belongs to customer " +
                                      std::to_string(source.customerId) +
                                      ", who is not in the customers file. The order was kept.");
        } else {
            order.customerId = customerIt->second;
        }

        for (const LegacyOrderLine& sourceLine : source.lines) {
            OrderLine line;
            line.productName = sourceLine.name;
            line.productionDate = sourceLine.productionDate;
            line.expirationDate = sourceLine.expirationDate;
            line.unitPrice = sourceLine.price;
            line.quantity = sourceLine.quantity;
            const auto codeIt = productCodeMap.find(sourceLine.code);
            if (codeIt == productCodeMap.end()) {
                line.productCode = sourceLine.code;
                report.warnings.push_back("Order " + std::to_string(id) + " contains product '" +
                                          sourceLine.name + "' (code " +
                                          std::to_string(sourceLine.code) +
                                          ") which is no longer in the product list. The line was "
                                          "kept as history.");
            } else {
                line.productCode = codeIt->second;
            }
            if (line.quantity <= 0) {
                ++report.orderLinesDropped;
                report.warnings.push_back("Order " + std::to_string(id) + " had a line for '" +
                                          sourceLine.name + "' with quantity " +
                                          std::to_string(line.quantity) + "; it was dropped.");
                continue;
            }
            order.lines.push_back(line);
        }

        const double computed = order.total();
        if (std::fabs(computed - source.storedTotal) > 0.01) {
            report.warnings.push_back("Order " + std::to_string(id) + " was saved with a total of " +
                                      std::to_string(source.storedTotal) + " but its lines add up to " +
                                      std::to_string(computed) + ". The recalculated total is used.");
        }
        newOrders.push_back(order);
    }

    const Status status = store.replaceAll(std::move(newProducts), std::move(newCustomers),
                                           std::move(newOrders));
    if (!status.ok()) return status;

    report.productsImported = static_cast<int>(store.products().size());
    report.customersImported = static_cast<int>(store.customers().size());
    report.ordersImported = static_cast<int>(store.orders().size());
    return Status::success();
}

}  // namespace legacy
}  // namespace supermarket
