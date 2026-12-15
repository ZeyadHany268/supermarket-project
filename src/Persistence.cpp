#include "supermarket/Persistence.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "supermarket/Json.hpp"

namespace supermarket {
namespace persistence {
namespace {

namespace fs = std::filesystem;

std::string timestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto seconds = std::chrono::system_clock::to_time_t(now);
    std::tm parts{};
#if defined(_WIN32)
    localtime_s(&parts, &seconds);
#else
    localtime_r(&seconds, &parts);
#endif
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%04d%02d%02d-%02d%02d%02d", parts.tm_year + 1900,
                  parts.tm_mon + 1, parts.tm_mday, parts.tm_hour, parts.tm_min, parts.tm_sec);
    return buffer;
}

json::Value dateToJson(const Date& date) {
    json::Object object;
    object["day"] = json::Value(date.day);
    object["month"] = json::Value(date.month);
    object["year"] = json::Value(date.year);
    return json::Value(std::move(object));
}

bool dateFromJson(const json::Value* value, Date& out) {
    if (value == nullptr || !value->isObject()) return false;
    long long day = 0, month = 0, year = 0;
    const json::Value* dayValue = value->find("day");
    const json::Value* monthValue = value->find("month");
    const json::Value* yearValue = value->find("year");
    if (dayValue == nullptr || monthValue == nullptr || yearValue == nullptr) return false;
    if (!dayValue->getInt(day) || !monthValue->getInt(month) || !yearValue->getInt(year)) return false;
    out.day = static_cast<int>(day);
    out.month = static_cast<int>(month);
    out.year = static_cast<int>(year);
    return true;
}

bool readInt(const json::Value& object, const char* key, long long& out) {
    const json::Value* value = object.find(key);
    return value != nullptr && value->getInt(out);
}

bool readDouble(const json::Value& object, const char* key, double& out) {
    const json::Value* value = object.find(key);
    return value != nullptr && value->getDouble(out);
}

bool readString(const json::Value& object, const char* key, std::string& out) {
    const json::Value* value = object.find(key);
    if (value == nullptr || !value->isString()) return false;
    out = value->asString();
    return true;
}

json::Value productToJson(const Product& product) {
    json::Object object;
    object["code"] = json::Value(product.code);
    object["name"] = json::Value(product.name);
    object["category"] = json::Value(product.category);
    object["productionDate"] = dateToJson(product.productionDate);
    object["expirationDate"] = dateToJson(product.expirationDate);
    object["price"] = json::Value(product.price);
    object["quantity"] = json::Value(product.quantity);
    return json::Value(std::move(object));
}

json::Value customerToJson(const Customer& person) {
    json::Object object;
    object["id"] = json::Value(person.id);
    object["name"] = json::Value(person.name);
    object["phone"] = json::Value(person.phone);
    object["location"] = json::Value(person.location);
    return json::Value(std::move(object));
}

json::Value orderToJson(const Order& order) {
    json::Array lines;
    for (const OrderLine& line : order.lines) {
        json::Object object;
        object["productCode"] = json::Value(line.productCode);
        object["productName"] = json::Value(line.productName);
        object["productionDate"] = dateToJson(line.productionDate);
        object["expirationDate"] = dateToJson(line.expirationDate);
        object["unitPrice"] = json::Value(line.unitPrice);
        object["quantity"] = json::Value(line.quantity);
        lines.push_back(json::Value(std::move(object)));
    }
    json::Object object;
    object["id"] = json::Value(order.id);
    object["customerId"] = json::Value(order.customerId);
    object["total"] = json::Value(order.total());  // readable, recomputed on load
    object["lines"] = json::Value(std::move(lines));
    return json::Value(std::move(object));
}

}  // namespace

std::string toJson(const Store& store) {
    json::Array products;
    for (const Product& item : store.products()) products.push_back(productToJson(item));
    json::Array customers;
    for (const Customer& item : store.customers()) customers.push_back(customerToJson(item));
    json::Array orders;
    for (const Order& item : store.orders()) orders.push_back(orderToJson(item));

    json::Object root;
    root["schemaVersion"] = json::Value(kSchemaVersion);
    root["products"] = json::Value(std::move(products));
    root["customers"] = json::Value(std::move(customers));
    root["orders"] = json::Value(std::move(orders));
    return json::serialize(json::Value(std::move(root))) + "\n";
}

Status fromJson(Store& store, const std::string& text) {
    json::Value root;
    std::string error;
    if (!json::parse(text, root, error)) {
        return Status::failure(ErrorCode::ParseError, "The save file is not valid JSON: " + error);
    }
    if (!root.isObject()) {
        return Status::failure(ErrorCode::ParseError, "The save file must contain a JSON object.");
    }

    const json::Value* versionValue = root.find("schemaVersion");
    if (versionValue == nullptr) {
        return Status::failure(ErrorCode::ParseError, "The save file has no schemaVersion.");
    }
    long long version = 0;
    if (!versionValue->getInt(version)) {
        return Status::failure(ErrorCode::ParseError, "schemaVersion must be a whole number.");
    }
    if (version <= 0) {
        return Status::failure(ErrorCode::ParseError, "schemaVersion must be positive.");
    }
    if (version > kSchemaVersion) {
        return Status::failure(
            ErrorCode::ParseError,
            "The save file was written by a newer version (schema " + std::to_string(version) +
                ", this build understands up to " + std::to_string(kSchemaVersion) + ").");
    }
    // version < kSchemaVersion: nothing to convert yet. Version 1 is the first
    // schema, so an older number cannot occur; the branch exists so the next
    // bump has an obvious place to convert.

    std::vector<Product> products;
    std::vector<Customer> customers;
    std::vector<Order> orders;

    const json::Value* productsValue = root.find("products");
    if (productsValue != nullptr && !productsValue->isNull()) {
        if (!productsValue->isArray()) {
            return Status::failure(ErrorCode::ParseError, "\"products\" must be a list.");
        }
        for (const json::Value& entry : productsValue->asArray()) {
            if (!entry.isObject()) {
                return Status::failure(ErrorCode::ParseError, "Each product must be an object.");
            }
            Product item;
            long long code = 0, quantity = 0;
            if (!readInt(entry, "code", code) || !readInt(entry, "quantity", quantity) ||
                !readString(entry, "name", item.name) || !readString(entry, "category", item.category) ||
                !readDouble(entry, "price", item.price) ||
                !dateFromJson(entry.find("productionDate"), item.productionDate) ||
                !dateFromJson(entry.find("expirationDate"), item.expirationDate)) {
                return Status::failure(ErrorCode::ParseError, "A product record is incomplete.");
            }
            item.code = static_cast<int>(code);
            item.quantity = static_cast<int>(quantity);
            products.push_back(item);
        }
    }

    const json::Value* customersValue = root.find("customers");
    if (customersValue != nullptr && !customersValue->isNull()) {
        if (!customersValue->isArray()) {
            return Status::failure(ErrorCode::ParseError, "\"customers\" must be a list.");
        }
        for (const json::Value& entry : customersValue->asArray()) {
            if (!entry.isObject()) {
                return Status::failure(ErrorCode::ParseError, "Each customer must be an object.");
            }
            Customer item;
            long long id = 0;
            if (!readInt(entry, "id", id) || !readString(entry, "name", item.name) ||
                !readString(entry, "phone", item.phone) ||
                !readString(entry, "location", item.location)) {
                return Status::failure(ErrorCode::ParseError, "A customer record is incomplete.");
            }
            item.id = static_cast<int>(id);
            customers.push_back(item);
        }
    }

    const json::Value* ordersValue = root.find("orders");
    if (ordersValue != nullptr && !ordersValue->isNull()) {
        if (!ordersValue->isArray()) {
            return Status::failure(ErrorCode::ParseError, "\"orders\" must be a list.");
        }
        for (const json::Value& entry : ordersValue->asArray()) {
            if (!entry.isObject()) {
                return Status::failure(ErrorCode::ParseError, "Each order must be an object.");
            }
            Order order;
            long long id = 0, customerId = 0;
            if (!readInt(entry, "id", id) || !readInt(entry, "customerId", customerId)) {
                return Status::failure(ErrorCode::ParseError, "An order record is incomplete.");
            }
            order.id = static_cast<int>(id);
            order.customerId = static_cast<int>(customerId);
            const json::Value* linesValue = entry.find("lines");
            if (linesValue != nullptr && !linesValue->isNull()) {
                if (!linesValue->isArray()) {
                    return Status::failure(ErrorCode::ParseError, "An order's lines must be a list.");
                }
                for (const json::Value& lineValue : linesValue->asArray()) {
                    if (!lineValue.isObject()) {
                        return Status::failure(ErrorCode::ParseError, "Each order line must be an object.");
                    }
                    OrderLine line;
                    long long productCode = 0, quantity = 0;
                    if (!readInt(lineValue, "productCode", productCode) ||
                        !readInt(lineValue, "quantity", quantity) ||
                        !readString(lineValue, "productName", line.productName) ||
                        !readDouble(lineValue, "unitPrice", line.unitPrice) ||
                        !dateFromJson(lineValue.find("productionDate"), line.productionDate) ||
                        !dateFromJson(lineValue.find("expirationDate"), line.expirationDate)) {
                        return Status::failure(ErrorCode::ParseError, "An order line is incomplete.");
                    }
                    line.productCode = static_cast<int>(productCode);
                    line.quantity = static_cast<int>(quantity);
                    order.lines.push_back(line);
                }
            }
            orders.push_back(order);
        }
    }

    // replaceAll validates identity (no duplicate or missing ids) and refuses
    // the whole file rather than loading something that cannot be looked up.
    return store.replaceAll(std::move(products), std::move(customers), std::move(orders));
}

LoadOutcome load(Store& store, const std::filesystem::path& file) {
    LoadOutcome outcome;
    std::error_code ignored;
    if (!fs::exists(file, ignored)) {
        outcome.fileMissing = true;
        outcome.status = Status::success();
        outcome.note = "No save file yet at " + file.string() + "; starting with an empty store.";
        return outcome;
    }

    std::ifstream input(file, std::ios::binary);
    if (!input) {
        outcome.status = Status::failure(ErrorCode::StorageError,
                                         "Could not open " + file.string() + " for reading.");
        return outcome;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const bool readFailed = input.bad();
    // Windows refuses to move a file that is still open, so the handle is
    // closed before anything below tries to set this file aside.
    input.close();
    if (readFailed) {
        outcome.status = Status::failure(ErrorCode::StorageError,
                                         "Could not read " + file.string() + ".");
        return outcome;
    }

    Store loaded;
    const Status status = fromJson(loaded, buffer.str());
    if (status.ok()) {
        store = std::move(loaded);
        outcome.status = Status::success();
        return outcome;
    }

    // Keep the unusable file instead of overwriting it on the next save.
    const fs::path aside = file.string() + ".corrupt-" + timestamp();
    std::error_code renameError;
    fs::rename(file, aside, renameError);
    if (renameError) {
        // A rename can be refused (another handle, a different volume), so fall
        // back to copying the bytes and deleting the original.
        std::error_code copyError;
        fs::copy_file(file, aside, fs::copy_options::overwrite_existing, copyError);
        if (!copyError) {
            std::error_code removeError;
            fs::remove(file, removeError);
            if (!removeError) renameError.clear();
        }
    }
    outcome.recovered = true;
    if (renameError) {
        outcome.recoveredPath.clear();
        outcome.note = "The save file could not be read (" + status.message() +
                       ") and could not be moved aside: " + renameError.message() +
                       ". It will NOT be overwritten until it is fixed or moved.";
        outcome.status = Status::failure(ErrorCode::StorageError, outcome.note);
        return outcome;
    }
    outcome.recoveredPath = aside.string();
    outcome.note = "The save file could not be read (" + status.message() +
                   "). It was kept as " + aside.string() + " and a fresh store was started.";
    outcome.status = Status::success();
    return outcome;
}

Status save(const Store& store, const std::filesystem::path& file) {
    std::error_code ignored;
    const fs::path directory = file.parent_path();
    if (!directory.empty()) {
        fs::create_directories(directory, ignored);
        if (!fs::exists(directory, ignored)) {
            return Status::failure(ErrorCode::StorageError,
                                   "Could not create " + directory.string() + ".");
        }
    }

    const std::string payload = toJson(store);
    const fs::path temporary = file.string() + ".tmp";
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) {
            return Status::failure(ErrorCode::StorageError,
                                   "Could not open " + temporary.string() + " for writing.");
        }
        output << payload;
        output.flush();
        if (!output) {
            return Status::failure(ErrorCode::StorageError,
                                   "Could not write " + temporary.string() + ".");
        }
    }

    // Rename is atomic on the same filesystem, so a crash mid-write leaves the
    // previous save intact instead of a half-written file.
    std::error_code renameError;
    fs::rename(temporary, file, renameError);
    if (renameError) {
        std::error_code removeError;
        fs::remove(temporary, removeError);
        return Status::failure(ErrorCode::StorageError,
                               "Could not replace " + file.string() + ": " + renameError.message());
    }
    return Status::success();
}

}  // namespace persistence
}  // namespace supermarket
