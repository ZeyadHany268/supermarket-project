// The supermarket domain model: products, customers, orders and the rules that
// connect them.
//
// Store owns all data and contains no console input or output. A caller
// (command line front end today, GUI later) drives it and renders the results.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "supermarket/Status.hpp"
#include "supermarket/Types.hpp"

namespace supermarket {

class Store {
public:
    Store() = default;

    // ---- categories -------------------------------------------------------
    static const std::vector<Category>& categories();
    static bool isKnownCategory(const std::string& slug);
    static std::string categoryDisplayName(const std::string& slug);

    // ---- read access ------------------------------------------------------
    const std::vector<Product>& products() const { return products_; }
    const std::vector<Customer>& customers() const { return customers_; }
    const std::vector<Order>& orders() const { return orders_; }

    const Product* product(int code) const;
    // Exact, case-sensitive match on the first product with that name, which is
    // what the old search did.
    const Product* productByName(const std::string& name) const;
    std::vector<const Product*> productsInCategory(const std::string& slug) const;
    std::vector<const Product*> productsInPriceRange(double minPrice, double maxPrice) const;
    // Products expiring strictly inside the next `windowDays` days.
    std::vector<const Product*> productsNearingExpiry(const Date& today, int windowDays) const;
    std::vector<const Product*> productsBelowStock(int threshold) const;

    const Customer* customer(int id) const;
    std::vector<const Customer*> customersByName(const std::string& name) const;
    // Customer login is id + name, as it was in the old program.
    const Customer* authenticateCustomer(int id, const std::string& name) const;

    const Order* order(int id) const;
    std::vector<const Order*> ordersForCustomer(int customerId) const;

    bool authenticateAdmin(const std::string& user, const std::string& password) const;

    // ---- product mutations ------------------------------------------------
    Result<int> addProduct(const ProductInput& input);
    Status setProductName(int code, const std::string& name);
    Status setProductPrice(int code, double price);
    Status setProductQuantity(int code, int quantity);
    Status setProductProductionDate(int code, const Date& date);
    Status setProductExpirationDate(int code, const Date& date);
    Status restockProduct(int code, int amount);
    // Removes the product. Order lines that refer to it are kept as history.
    Status removeProduct(int code);

    // ---- customer mutations -----------------------------------------------
    Result<int> registerCustomer(const std::string& name,
                                 const std::string& phone,
                                 const std::string& location);
    Status setCustomerName(int id, const std::string& name);
    Status setCustomerPhone(int id, const std::string& phone);
    Status setCustomerLocation(int id, const std::string& location);
    Status removeCustomer(int id);

    // ---- order mutations --------------------------------------------------
    struct OrderRequest {
        int productCode = 0;
        int quantity = 0;
    };

    // Validates every line, then commits: stock is decremented once, after the
    // whole order is known good, so a rejected line cannot leave stock moved.
    Result<int> createOrder(int customerId, const std::vector<OrderRequest>& items);
    Status addOrderLine(int orderId, int customerId, int productCode, int quantity);
    Status removeOrderLine(int orderId, int customerId, std::size_t lineIndex);
    Status changeOrderLineQuantity(int orderId, int customerId, std::size_t lineIndex,
                                   int newQuantity);
    Status deleteOrder(int orderId, int customerId);

    // ---- reports ----------------------------------------------------------
    SalesReport salesReport() const;
    OrderStatistics orderStatistics() const;

    // ---- loading and tests ------------------------------------------------
    // Replaces all data after validating it. Used by the JSON loader and the
    // legacy importer; not part of the interactive flow.
    Status replaceAll(std::vector<Product> products,
                      std::vector<Customer> customers,
                      std::vector<Order> orders);
    bool isEmpty() const;

    // Next identifiers the store would hand out.
    int nextProductCode() const;
    int nextCustomerId() const;
    int nextOrderId() const;

private:
    Product* mutableProduct(int code);
    Customer* mutableCustomer(int id);
    Order* mutableOrder(int id);
    Order* mutableOrderFor(int orderId, int customerId, Status& failure);

    std::vector<Product> products_;
    std::vector<Customer> customers_;
    std::vector<Order> orders_;
};

// Admin credentials. The original program hard-coded admin/1234 in the login
// function; they live here in one named place, with the same values, so the
// behaviour is unchanged and the weak default is easy to find.
extern const char* const kDefaultAdminUser;
extern const char* const kDefaultAdminPassword;

}  // namespace supermarket
