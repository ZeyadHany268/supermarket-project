// Value types the store works with.
//
// One product record lives in exactly one place: Store::products(). The old
// project kept a second copy inside each category array and re-synced them with
// apllyChangesToCategories(); that function has no equivalent here because
// there is nothing to sync.
#pragma once

#include <string>
#include <vector>

#include "supermarket/Date.hpp"

namespace supermarket {

// A shelf category. Categories are fixed in the original program (legumes,
// rice, fish, sauces, sweets, canned, cleaning, newproducts) so they are data
// here rather than eight globals.
struct Category {
    std::string slug;         // stored on the product, e.g. "legumes"
    std::string displayName;  // shown to people, e.g. "Legumes"
};

struct Product {
    int code = 0;  // stable identifier, never reused
    std::string name;
    std::string category;  // Category::slug
    Date productionDate;
    Date expirationDate;
    double price = 0.0;
    int quantity = 0;
};

// What a caller supplies when creating a product; the code is assigned by the
// store so it cannot collide with an existing one.
struct ProductInput {
    std::string name;
    std::string category;
    Date productionDate;
    Date expirationDate;
    double price = 0.0;
    int quantity = 0;
};

struct Customer {
    int id = 0;
    std::string name;
    std::string phone;
    std::string location;
};

// One line of an order. The product's name, dates and price are copied in when
// the line is created, exactly as the old program copied whole product structs
// into the order, so that later price changes do not rewrite past orders.
struct OrderLine {
    int productCode = 0;
    std::string productName;
    Date productionDate;
    Date expirationDate;
    double unitPrice = 0.0;
    int quantity = 0;

    double lineTotal() const { return unitPrice * static_cast<double>(quantity); }
};

struct Order {
    int id = 0;
    int customerId = 0;
    std::vector<OrderLine> lines;

    // Sum of the lines. Recomputing beats trusting a stored field: the old
    // project recalculated this in several places and stored it in others.
    double total() const;
    int itemCount() const;   // number of lines
    int unitCount() const;   // sum of quantities
};

struct SalesReport {
    int orderCount = 0;
    int unitsSold = 0;
    double revenue = 0.0;
};

struct CustomerOrderCount {
    int customerId = 0;
    std::string customerName;
    int orderCount = 0;
};

struct OrderStatistics {
    int totalOrders = 0;
    std::vector<CustomerOrderCount> perCustomer;  // only customers with orders
};

}  // namespace supermarket
