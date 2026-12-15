#include "supermarket/Store.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace supermarket {

const char* const kDefaultAdminUser = "admin";
const char* const kDefaultAdminPassword = "1234";

namespace {

const std::vector<Category>& categoryTable() {
    static const std::vector<Category> table = {
        {"legumes", "Legumes"},
        {"rice", "Rice"},
        {"fish", "Fish"},
        {"sauces", "Sauces"},
        {"sweets", "Sweets"},
        {"canned", "Canned Food"},
        {"cleaning", "Cleaning Products"},
        {"newproducts", "New Products"},
    };
    return table;
}

std::string trimmed(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    auto isSpace = [](char c) {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
    };
    while (begin < end && isSpace(text[begin])) ++begin;
    while (end > begin && isSpace(text[end - 1])) --end;
    return text.substr(begin, end - begin);
}

bool isBlank(const std::string& text) { return trimmed(text).empty(); }

// A phone number is free text in the old program. Keep that freedom but reject
// the obvious nonsense: nothing at all, or characters no phone number contains.
bool looksLikePhone(const std::string& phone) {
    const std::string value = trimmed(phone);
    if (value.empty() || value.size() > 40) return false;
    bool hasDigit = false;
    for (char c : value) {
        const bool allowed = (c >= '0' && c <= '9') || c == '+' || c == '-' || c == ' ' ||
                             c == '(' || c == ')';
        if (!allowed) return false;
        if (c >= '0' && c <= '9') hasDigit = true;
    }
    return hasDigit;
}

Status requireProductName(const std::string& name) {
    if (isBlank(name)) {
        return Status::failure(ErrorCode::InvalidArgument, "Product name cannot be empty.");
    }
    if (trimmed(name).size() > 60) {
        return Status::failure(ErrorCode::InvalidArgument, "Product name is too long (60 characters max).");
    }
    return Status::success();
}

Status requireCustomerName(const std::string& name) {
    if (isBlank(name)) {
        return Status::failure(ErrorCode::InvalidArgument, "Customer name cannot be empty.");
    }
    if (trimmed(name).size() > 60) {
        return Status::failure(ErrorCode::InvalidArgument, "Customer name is too long (60 characters max).");
    }
    return Status::success();
}

Status requirePrice(double price) {
    if (!std::isfinite(price)) {
        return Status::failure(ErrorCode::InvalidArgument, "Price must be a real number.");
    }
    if (price < 0.0) {
        return Status::failure(ErrorCode::InvalidArgument, "Price cannot be negative.");
    }
    if (price > 1000000000.0) {
        return Status::failure(ErrorCode::InvalidArgument, "Price is unrealistically large.");
    }
    return Status::success();
}

Status requireStock(int quantity) {
    if (quantity < 0) {
        return Status::failure(ErrorCode::InvalidArgument, "Quantity cannot be negative.");
    }
    return Status::success();
}

Status requireDates(const Date& production, const Date& expiration) {
    if (!isValidDate(production)) {
        return Status::failure(ErrorCode::InvalidDate,
                               "Production date " + formatDate(production) + " is not a real date.");
    }
    if (!isValidDate(expiration)) {
        return Status::failure(ErrorCode::InvalidDate,
                               "Expiration date " + formatDate(expiration) + " is not a real date.");
    }
    if (expiration < production) {
        return Status::failure(ErrorCode::InvalidDate,
                               "Expiration date " + formatDate(expiration) +
                                   " is before the production date " + formatDate(production) + ".");
    }
    return Status::success();
}

}  // namespace

double Order::total() const {
    double sum = 0.0;
    for (const OrderLine& line : lines) sum += line.lineTotal();
    return sum;
}

int Order::itemCount() const { return static_cast<int>(lines.size()); }

int Order::unitCount() const {
    int sum = 0;
    for (const OrderLine& line : lines) sum += line.quantity;
    return sum;
}

const std::vector<Category>& Store::categories() { return categoryTable(); }

bool Store::isKnownCategory(const std::string& slug) {
    for (const Category& category : categoryTable()) {
        if (category.slug == slug) return true;
    }
    return false;
}

std::string Store::categoryDisplayName(const std::string& slug) {
    for (const Category& category : categoryTable()) {
        if (category.slug == slug) return category.displayName;
    }
    return slug;
}

// ---------------------------------------------------------------- read access

const Product* Store::product(int code) const {
    for (const Product& item : products_) {
        if (item.code == code) return &item;
    }
    return nullptr;
}

const Product* Store::productByName(const std::string& name) const {
    for (const Product& item : products_) {
        if (item.name == name) return &item;
    }
    return nullptr;
}

std::vector<const Product*> Store::productsInCategory(const std::string& slug) const {
    std::vector<const Product*> result;
    for (const Product& item : products_) {
        if (item.category == slug) result.push_back(&item);
    }
    return result;
}

std::vector<const Product*> Store::productsInPriceRange(double minPrice, double maxPrice) const {
    std::vector<const Product*> result;
    for (const Product& item : products_) {
        if (item.price >= minPrice && item.price <= maxPrice) result.push_back(&item);
    }
    return result;
}

std::vector<const Product*> Store::productsNearingExpiry(const Date& today, int windowDays) const {
    std::vector<const Product*> result;
    if (!isValidDate(today) || windowDays <= 0) return result;
    for (const Product& item : products_) {
        // A product whose expiry was never recorded cannot be judged, so it is
        // left out rather than guessed at.
        if (!isValidDate(item.expirationDate)) continue;
        const int daysRemaining = daysBetween(item.expirationDate, today);
        // Same window as the old report: strictly inside, so a product expiring
        // today or already expired is not listed.
        if (daysRemaining > 0 && daysRemaining < windowDays) result.push_back(&item);
    }
    return result;
}

std::vector<const Product*> Store::productsBelowStock(int threshold) const {
    std::vector<const Product*> result;
    for (const Product& item : products_) {
        if (item.quantity < threshold) result.push_back(&item);
    }
    return result;
}

const Customer* Store::customer(int id) const {
    for (const Customer& item : customers_) {
        if (item.id == id) return &item;
    }
    return nullptr;
}

std::vector<const Customer*> Store::customersByName(const std::string& name) const {
    std::vector<const Customer*> result;
    for (const Customer& item : customers_) {
        if (item.name == name) result.push_back(&item);
    }
    return result;
}

const Customer* Store::authenticateCustomer(int id, const std::string& name) const {
    for (const Customer& item : customers_) {
        if (item.id == id && item.name == name) return &item;
    }
    return nullptr;
}

const Order* Store::order(int id) const {
    for (const Order& item : orders_) {
        if (item.id == id) return &item;
    }
    return nullptr;
}

std::vector<const Order*> Store::ordersForCustomer(int customerId) const {
    std::vector<const Order*> result;
    for (const Order& item : orders_) {
        if (item.customerId == customerId) result.push_back(&item);
    }
    return result;
}

bool Store::authenticateAdmin(const std::string& user, const std::string& password) const {
    return user == kDefaultAdminUser && password == kDefaultAdminPassword;
}

// ----------------------------------------------------------- product mutations

Result<int> Store::addProduct(const ProductInput& input) {
    Status status = requireProductName(input.name);
    if (!status.ok()) return Result<int>(status);
    if (!isKnownCategory(input.category)) {
        return Result<int>(ErrorCode::InvalidArgument,
                           "Unknown category '" + input.category + "'.");
    }
    status = requirePrice(input.price);
    if (!status.ok()) return Result<int>(status);
    status = requireStock(input.quantity);
    if (!status.ok()) return Result<int>(status);
    status = requireDates(input.productionDate, input.expirationDate);
    if (!status.ok()) return Result<int>(status);

    Product created;
    created.code = nextProductCode();
    created.name = trimmed(input.name);
    created.category = input.category;
    created.productionDate = input.productionDate;
    created.expirationDate = input.expirationDate;
    created.price = input.price;
    created.quantity = input.quantity;
    products_.push_back(created);
    return Result<int>(created.code);
}

Status Store::setProductName(int code, const std::string& name) {
    Product* target = mutableProduct(code);
    if (target == nullptr) {
        return Status::failure(ErrorCode::ProductNotFound,
                               "Invalid product code " + std::to_string(code) + ".");
    }
    Status status = requireProductName(name);
    if (!status.ok()) return status;
    target->name = trimmed(name);
    return Status::success();
}

Status Store::setProductPrice(int code, double price) {
    Product* target = mutableProduct(code);
    if (target == nullptr) {
        return Status::failure(ErrorCode::ProductNotFound,
                               "Invalid product code " + std::to_string(code) + ".");
    }
    Status status = requirePrice(price);
    if (!status.ok()) return status;
    target->price = price;
    return Status::success();
}

Status Store::setProductQuantity(int code, int quantity) {
    Product* target = mutableProduct(code);
    if (target == nullptr) {
        return Status::failure(ErrorCode::ProductNotFound,
                               "Invalid product code " + std::to_string(code) + ".");
    }
    Status status = requireStock(quantity);
    if (!status.ok()) return status;
    target->quantity = quantity;
    return Status::success();
}

Status Store::setProductProductionDate(int code, const Date& date) {
    Product* target = mutableProduct(code);
    if (target == nullptr) {
        return Status::failure(ErrorCode::ProductNotFound,
                               "Invalid product code " + std::to_string(code) + ".");
    }
    Status status = requireDates(date, target->expirationDate);
    if (!status.ok()) return status;
    target->productionDate = date;
    return Status::success();
}

Status Store::setProductExpirationDate(int code, const Date& date) {
    Product* target = mutableProduct(code);
    if (target == nullptr) {
        return Status::failure(ErrorCode::ProductNotFound,
                               "Invalid product code " + std::to_string(code) + ".");
    }
    Status status = requireDates(target->productionDate, date);
    if (!status.ok()) return status;
    target->expirationDate = date;
    return Status::success();
}

Status Store::restockProduct(int code, int amount) {
    Product* target = mutableProduct(code);
    if (target == nullptr) {
        return Status::failure(ErrorCode::ProductNotFound,
                               "Product not found! Code " + std::to_string(code) + ".");
    }
    if (amount <= 0) {
        return Status::failure(ErrorCode::InvalidArgument,
                               "Restock quantity must be a positive number.");
    }
    if (target->quantity > 2000000000 - amount) {
        return Status::failure(ErrorCode::InvalidArgument, "Quantity would overflow.");
    }
    target->quantity += amount;
    return Status::success();
}

Status Store::removeProduct(int code) {
    const auto it = std::find_if(products_.begin(), products_.end(),
                                 [code](const Product& item) { return item.code == code; });
    if (it == products_.end()) {
        return Status::failure(ErrorCode::ProductNotFound, "Invalid product code!");
    }
    // Codes are stable identifiers now, so the remaining products keep theirs
    // and order lines keep pointing at the product they were sold from.
    products_.erase(it);
    return Status::success();
}

// ---------------------------------------------------------- customer mutations

Result<int> Store::registerCustomer(const std::string& name, const std::string& phone,
                                    const std::string& location) {
    Status status = requireCustomerName(name);
    if (!status.ok()) return Result<int>(status);
    if (!looksLikePhone(phone)) {
        return Result<int>(ErrorCode::InvalidArgument,
                           "Phone number must contain digits and only digits, '+', '-', "
                           "spaces or brackets.");
    }
    if (isBlank(location)) {
        return Result<int>(ErrorCode::InvalidArgument, "Location cannot be empty.");
    }
    if (trimmed(location).size() > 80) {
        return Result<int>(ErrorCode::InvalidArgument, "Location is too long (80 characters max).");
    }

    Customer created;
    created.id = nextCustomerId();
    created.name = trimmed(name);
    created.phone = trimmed(phone);
    created.location = trimmed(location);
    customers_.push_back(created);
    return Result<int>(created.id);
}

Status Store::setCustomerName(int id, const std::string& name) {
    Customer* target = mutableCustomer(id);
    if (target == nullptr) {
        return Status::failure(ErrorCode::CustomerNotFound, "Invalid customer id");
    }
    Status status = requireCustomerName(name);
    if (!status.ok()) return status;
    target->name = trimmed(name);
    return Status::success();
}

Status Store::setCustomerPhone(int id, const std::string& phone) {
    Customer* target = mutableCustomer(id);
    if (target == nullptr) {
        return Status::failure(ErrorCode::CustomerNotFound, "Invalid customer id");
    }
    if (!looksLikePhone(phone)) {
        return Status::failure(ErrorCode::InvalidArgument,
                               "Phone number must contain digits and only digits, '+', '-', "
                               "spaces or brackets.");
    }
    target->phone = trimmed(phone);
    return Status::success();
}

Status Store::setCustomerLocation(int id, const std::string& location) {
    Customer* target = mutableCustomer(id);
    if (target == nullptr) {
        return Status::failure(ErrorCode::CustomerNotFound, "Invalid customer id");
    }
    if (isBlank(location)) {
        return Status::failure(ErrorCode::InvalidArgument, "Location cannot be empty.");
    }
    if (trimmed(location).size() > 80) {
        return Status::failure(ErrorCode::InvalidArgument, "Location is too long (80 characters max).");
    }
    target->location = trimmed(location);
    return Status::success();
}

Status Store::removeCustomer(int id) {
    const auto it = std::find_if(customers_.begin(), customers_.end(),
                                 [id](const Customer& item) { return item.id == id; });
    if (it == customers_.end()) {
        return Status::failure(ErrorCode::CustomerNotFound, "Invalid customer id");
    }
    // The old program blanked the record in place, which let the next
    // registration take over that id and inherit the deleted customer's orders.
    // Removing the record and never reusing ids closes that hole. Their past
    // orders stay in the sales figures, as they did before.
    customers_.erase(it);
    return Status::success();
}

// ------------------------------------------------------------- order mutations

Result<int> Store::createOrder(int customerId, const std::vector<OrderRequest>& items) {
    if (customer(customerId) == nullptr) {
        return Result<int>(ErrorCode::CustomerNotFound, "Invalid customer id");
    }
    if (items.empty()) {
        return Result<int>(ErrorCode::EmptyOrder, "An order needs at least one product.");
    }

    // Aggregate the demand per product so the same product on two lines is
    // checked against the stock once.
    std::vector<std::pair<int, int>> demand;  // productCode, quantity
    for (const OrderRequest& request : items) {
        if (request.quantity <= 0) {
            return Result<int>(ErrorCode::InvalidArgument,
                               "Invalid quantity! You must enter a positive number.");
        }
        bool merged = false;
        for (auto& entry : demand) {
            if (entry.first == request.productCode) {
                entry.second += request.quantity;
                merged = true;
                break;
            }
        }
        if (!merged) demand.emplace_back(request.productCode, request.quantity);
    }

    // Validate everything before touching any state.
    for (const auto& entry : demand) {
        const Product* item = product(entry.first);
        if (item == nullptr) {
            return Result<int>(ErrorCode::ProductNotFound,
                               "Invalid product code! " + std::to_string(entry.first));
        }
        if (item->quantity == 0) {
            return Result<int>(ErrorCode::InsufficientStock,
                               "Sorry, " + item->name + " isn't available right now!");
        }
        if (item->quantity < entry.second) {
            return Result<int>(ErrorCode::InsufficientStock,
                               "Not enough quantity available for " + item->name + "! Only " +
                                   std::to_string(item->quantity) + " available.");
        }
    }

    Order created;
    created.id = nextOrderId();
    created.customerId = customerId;
    for (const OrderRequest& request : items) {
        const Product& item = *product(request.productCode);
        OrderLine line;
        line.productCode = item.code;
        line.productName = item.name;
        line.productionDate = item.productionDate;
        line.expirationDate = item.expirationDate;
        line.unitPrice = item.price;
        line.quantity = request.quantity;
        created.lines.push_back(line);
    }
    for (const auto& entry : demand) {
        mutableProduct(entry.first)->quantity -= entry.second;
    }
    orders_.push_back(created);
    return Result<int>(created.id);
}

Status Store::addOrderLine(int orderId, int customerId, int productCode, int quantity) {
    Status failure = Status::success();
    Order* target = mutableOrderFor(orderId, customerId, failure);
    if (target == nullptr) return failure;

    const Product* item = product(productCode);
    if (item == nullptr) {
        return Status::failure(ErrorCode::ProductNotFound,
                               "Invalid product code! Please check the code and try again.");
    }
    if (quantity <= 0) {
        return Status::failure(ErrorCode::InvalidArgument,
                               "Invalid quantity! You must enter a positive number.");
    }
    if (item->quantity == 0) {
        return Status::failure(ErrorCode::InsufficientStock,
                               "Sorry, " + item->name + " isn't available right now!");
    }
    if (item->quantity < quantity) {
        return Status::failure(ErrorCode::InsufficientStock,
                               "Not enough quantity available! Only " +
                                   std::to_string(item->quantity) + " available.");
    }

    OrderLine line;
    line.productCode = item->code;
    line.productName = item->name;
    line.productionDate = item->productionDate;
    line.expirationDate = item->expirationDate;
    line.unitPrice = item->price;
    line.quantity = quantity;
    target->lines.push_back(line);
    mutableProduct(productCode)->quantity -= quantity;
    return Status::success();
}

Status Store::removeOrderLine(int orderId, int customerId, std::size_t lineIndex) {
    Status failure = Status::success();
    Order* target = mutableOrderFor(orderId, customerId, failure);
    if (target == nullptr) return failure;
    if (lineIndex >= target->lines.size()) {
        return Status::failure(ErrorCode::InvalidArgument, "Invalid item number!");
    }

    // Return the stock to the product the line was actually sold from. The old
    // code used the line's position as the product's array index here, which
    // restocked whichever product happened to sit at that position.
    const OrderLine removed = target->lines[lineIndex];
    if (Product* item = mutableProduct(removed.productCode)) {
        item->quantity += removed.quantity;
    }
    target->lines.erase(target->lines.begin() + static_cast<std::ptrdiff_t>(lineIndex));
    return Status::success();
}

Status Store::changeOrderLineQuantity(int orderId, int customerId, std::size_t lineIndex,
                                      int newQuantity) {
    Status failure = Status::success();
    Order* target = mutableOrderFor(orderId, customerId, failure);
    if (target == nullptr) return failure;
    if (lineIndex >= target->lines.size()) {
        return Status::failure(ErrorCode::InvalidArgument, "Invalid product number!");
    }
    if (newQuantity <= 0) {
        return Status::failure(ErrorCode::InvalidArgument, "Quantity must be positive!");
    }

    OrderLine& line = target->lines[lineIndex];
    Product* item = mutableProduct(line.productCode);
    if (item == nullptr) {
        // The product was deleted while the order still exists. The line can
        // still be edited, it just has no stock to draw from.
        line.quantity = newQuantity;
        return Status::success();
    }
    const int available = item->quantity + line.quantity;
    if (available < newQuantity) {
        return Status::failure(ErrorCode::InsufficientStock,
                               "Not enough quantity available! Only " +
                                   std::to_string(available) + " available.");
    }
    item->quantity = available - newQuantity;
    line.quantity = newQuantity;
    return Status::success();
}

Status Store::deleteOrder(int orderId, int customerId) {
    Status failure = Status::success();
    Order* target = mutableOrderFor(orderId, customerId, failure);
    if (target == nullptr) return failure;

    for (const OrderLine& line : target->lines) {
        if (Product* item = mutableProduct(line.productCode)) {
            item->quantity += line.quantity;
        }
    }
    const auto position = target - orders_.data();
    orders_.erase(orders_.begin() + position);
    return Status::success();
}

// ------------------------------------------------------------------- reporting

SalesReport Store::salesReport() const {
    SalesReport report;
    report.orderCount = static_cast<int>(orders_.size());
    for (const Order& item : orders_) {
        report.unitsSold += item.unitCount();
        report.revenue += item.total();
    }
    return report;
}

OrderStatistics Store::orderStatistics() const {
    OrderStatistics statistics;
    statistics.totalOrders = static_cast<int>(orders_.size());
    for (const Customer& person : customers_) {
        int count = 0;
        for (const Order& item : orders_) {
            if (item.customerId == person.id) ++count;
        }
        if (count > 0) {
            statistics.perCustomer.push_back({person.id, person.name, count});
        }
    }
    return statistics;
}

// -------------------------------------------------------- loading and testing

Status Store::replaceAll(std::vector<Product> products, std::vector<Customer> customers,
                         std::vector<Order> orders) {
    // Identity must be unique, otherwise every lookup becomes a lottery.
    for (std::size_t i = 0; i < products.size(); ++i) {
        if (products[i].code <= 0) {
            return Status::failure(ErrorCode::DuplicateCode, "A product has a missing code.");
        }
        for (std::size_t j = i + 1; j < products.size(); ++j) {
            if (products[i].code == products[j].code) {
                return Status::failure(ErrorCode::DuplicateCode,
                                       "Duplicate product code " + std::to_string(products[i].code) + ".");
            }
        }
    }
    for (std::size_t i = 0; i < customers.size(); ++i) {
        if (customers[i].id <= 0) {
            return Status::failure(ErrorCode::DuplicateCode, "A customer has a missing id.");
        }
        for (std::size_t j = i + 1; j < customers.size(); ++j) {
            if (customers[i].id == customers[j].id) {
                return Status::failure(ErrorCode::DuplicateCode,
                                       "Duplicate customer id " + std::to_string(customers[i].id) + ".");
            }
        }
    }
    for (std::size_t i = 0; i < orders.size(); ++i) {
        if (orders[i].id <= 0) {
            return Status::failure(ErrorCode::DuplicateCode, "An order has a missing id.");
        }
        for (std::size_t j = i + 1; j < orders.size(); ++j) {
            if (orders[i].id == orders[j].id) {
                return Status::failure(ErrorCode::DuplicateCode,
                                       "Duplicate order id " + std::to_string(orders[i].id) + ".");
            }
        }
    }

    products_ = std::move(products);
    customers_ = std::move(customers);
    orders_ = std::move(orders);
    return Status::success();
}

bool Store::isEmpty() const {
    return products_.empty() && customers_.empty() && orders_.empty();
}

int Store::nextProductCode() const {
    int next = 1;
    for (const Product& item : products_) {
        if (item.code >= next) next = item.code + 1;
    }
    return next;
}

int Store::nextCustomerId() const {
    int next = 1;
    for (const Customer& item : customers_) {
        if (item.id >= next) next = item.id + 1;
    }
    return next;
}

int Store::nextOrderId() const {
    int next = 1;
    for (const Order& item : orders_) {
        if (item.id >= next) next = item.id + 1;
    }
    return next;
}

Product* Store::mutableProduct(int code) {
    for (Product& item : products_) {
        if (item.code == code) return &item;
    }
    return nullptr;
}

Customer* Store::mutableCustomer(int id) {
    for (Customer& item : customers_) {
        if (item.id == id) return &item;
    }
    return nullptr;
}

Order* Store::mutableOrder(int id) {
    for (Order& item : orders_) {
        if (item.id == id) return &item;
    }
    return nullptr;
}

Order* Store::mutableOrderFor(int orderId, int customerId, Status& failure) {
    Order* target = mutableOrder(orderId);
    if (target == nullptr) {
        failure = Status::failure(ErrorCode::OrderNotFound, "Invalid Order ID");
        return nullptr;
    }
    if (target->customerId != customerId) {
        failure = Status::failure(ErrorCode::NotOwner,
                                  "Order not found or you don't have permission to change this order.");
        return nullptr;
    }
    return target;
}

}  // namespace supermarket
