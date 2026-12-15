// Rules the store enforces: products, customers, orders, stock and reports.

#include "test_framework.hpp"

#include <string>
#include <vector>

#include "supermarket/Date.hpp"
#include "supermarket/Status.hpp"
#include "supermarket/Store.hpp"

using supermarket::Date;
using supermarket::ErrorCode;
using supermarket::ProductInput;
using supermarket::Status;
using supermarket::Store;

namespace {

Date makeDate(int day, int month, int year) {
    Date date;
    date.day = day;
    date.month = month;
    date.year = year;
    return date;
}

ProductInput makeInput(const std::string& name, const std::string& category, double price, int quantity,
                       const Date& production, const Date& expiration) {
    ProductInput input;
    input.name = name;
    input.category = category;
    input.price = price;
    input.quantity = quantity;
    input.productionDate = production;
    input.expirationDate = expiration;
    return input;
}

// A store with two products and one customer, the starting point most tests use.
struct Fixture {
    Store store;
    int lentils = 0;
    int rice = 0;
    int customerId = 0;

    Fixture() {
        lentils = store.addProduct(makeInput("lentils", "legumes", 25.5, 40, makeDate(1, 1, 2025),
                                             makeDate(30, 12, 2026)))
                      .value();
        rice = store.addProduct(makeInput("basmati", "rice", 60.0, 10, makeDate(5, 2, 2025),
                                          makeDate(5, 2, 2027)))
                   .value();
        customerId = store.registerCustomer("zeyad", "+201280251155", "cairo").value();
    }
};

}  // namespace

TEST(product_codes_are_sequential_and_stable) {
    Fixture fixture;
    CHECK_EQ(fixture.lentils, 1);
    CHECK_EQ(fixture.rice, 2);
    CHECK_EQ(fixture.store.nextProductCode(), 3);

    // Deleting the first product must not renumber the second: order lines keep
    // pointing at the product they were sold from.
    CHECK(fixture.store.removeProduct(fixture.lentils).ok());
    CHECK(fixture.store.product(fixture.rice) != nullptr);
    CHECK_EQ(fixture.store.product(fixture.rice)->code, 2);
    CHECK(fixture.store.product(fixture.lentils) == nullptr);
    CHECK_EQ(fixture.store.nextProductCode(), 3);
}

TEST(add_product_rejects_bad_input) {
    Store store;
    const Date production = makeDate(1, 1, 2025);
    const Date expiration = makeDate(1, 1, 2026);

    CHECK_EQ(store.addProduct(makeInput("", "legumes", 10, 1, production, expiration)).code(),
             ErrorCode::InvalidArgument);
    CHECK_EQ(store.addProduct(makeInput("   ", "legumes", 10, 1, production, expiration)).code(),
             ErrorCode::InvalidArgument);
    CHECK_EQ(store.addProduct(makeInput("beans", "nonsense", 10, 1, production, expiration)).code(),
             ErrorCode::InvalidArgument);
    CHECK_EQ(store.addProduct(makeInput("beans", "legumes", -1, 1, production, expiration)).code(),
             ErrorCode::InvalidArgument);
    CHECK_EQ(store.addProduct(makeInput("beans", "legumes", 10, -5, production, expiration)).code(),
             ErrorCode::InvalidArgument);
    // 31 February is not a day.
    CHECK_EQ(store.addProduct(makeInput("beans", "legumes", 10, 1, makeDate(31, 2, 2025), expiration)).code(),
             ErrorCode::InvalidDate);
    // Expiry before production.
    CHECK_EQ(store.addProduct(makeInput("beans", "legumes", 10, 1, expiration, production)).code(),
             ErrorCode::InvalidDate);
    CHECK(store.products().empty());
    CHECK_EQ(store.addProduct(makeInput("beans", "legumes", 10, 1, production, expiration)).ok(), true);
    CHECK_EQ(store.products().size(), std::size_t(1));
}

TEST(edit_product_validates_and_keeps_dates_ordered) {
    Fixture fixture;
    CHECK(fixture.store.setProductPrice(fixture.lentils, 30.0).ok());
    CHECK_EQ(fixture.store.product(fixture.lentils)->price, 30.0);
    CHECK(!fixture.store.setProductPrice(fixture.lentils, -3.0).ok());
    CHECK_EQ(fixture.store.product(fixture.lentils)->price, 30.0);

    CHECK(!fixture.store.setProductExpirationDate(fixture.lentils, makeDate(1, 1, 2024)).ok());
    CHECK(!fixture.store.setProductProductionDate(fixture.lentils, makeDate(1, 1, 2027)).ok());
    CHECK(fixture.store.setProductExpirationDate(fixture.lentils, makeDate(1, 3, 2027)).ok());
    CHECK_EQ(fixture.store.product(fixture.lentils)->expirationDate, makeDate(1, 3, 2027));

    CHECK_EQ(fixture.store.setProductQuantity(999, 5).code(), ErrorCode::ProductNotFound);
    CHECK(!fixture.store.restockProduct(fixture.lentils, 0).ok());
    CHECK(fixture.store.restockProduct(fixture.lentils, 5).ok());
    CHECK_EQ(fixture.store.product(fixture.lentils)->quantity, 45);
}

TEST(product_queries) {
    Fixture fixture;
    fixture.store.addProduct(makeInput("tuna", "fish", 12.25, 3, makeDate(1, 1, 2025), makeDate(1, 1, 2027)));

    CHECK_EQ(fixture.store.productsInCategory("legumes").size(), std::size_t(1));
    CHECK_EQ(fixture.store.productsInCategory("cleaning").size(), std::size_t(0));
    CHECK(fixture.store.productByName("basmati") != nullptr);
    CHECK(fixture.store.productByName("Basmati") == nullptr);  // exact match, as before

    // Price bounds are inclusive.
    CHECK_EQ(fixture.store.productsInPriceRange(12.25, 25.5).size(), std::size_t(2));
    CHECK_EQ(fixture.store.productsInPriceRange(0, 12.24).size(), std::size_t(0));
    CHECK_EQ(fixture.store.productsBelowStock(5).size(), std::size_t(1));
    CHECK_EQ(fixture.store.productsBelowStock(11).size(), std::size_t(2));
}

TEST(near_expiry_window_uses_real_days) {
    Store store;
    const Date today = makeDate(1, 3, 2025);  // 2025 is not a leap year
    store.addProduct(makeInput("today", "legumes", 1, 1, makeDate(1, 1, 2025), makeDate(1, 3, 2025)));
    store.addProduct(makeInput("tomorrow", "legumes", 1, 1, makeDate(1, 1, 2025), makeDate(2, 3, 2025)));
    store.addProduct(makeInput("in29", "legumes", 1, 1, makeDate(1, 1, 2025), makeDate(30, 3, 2025)));
    store.addProduct(makeInput("in30", "legumes", 1, 1, makeDate(1, 1, 2025), makeDate(31, 3, 2025)));
    store.addProduct(makeInput("in31", "legumes", 1, 1, makeDate(1, 1, 2025), makeDate(1, 4, 2025)));
    store.addProduct(makeInput("expired", "legumes", 1, 1, makeDate(1, 1, 2025), makeDate(28, 2, 2025)));

    const std::vector<const supermarket::Product*> near = store.productsNearingExpiry(today, 30);
    CHECK_EQ(near.size(), std::size_t(2));  // tomorrow and in29; today and in30 are outside
    CHECK_EQ(near[0]->name, std::string("tomorrow"));
    CHECK_EQ(near[1]->name, std::string("in29"));
}

TEST(near_expiry_handles_leap_day) {
    Store store;
    // 2024 is a leap year, so 1 February + 29 days is 1 March.
    store.addProduct(makeInput("leap", "legumes", 1, 1, makeDate(1, 1, 2024), makeDate(1, 3, 2024)));
    const std::vector<const supermarket::Product*> near = store.productsNearingExpiry(makeDate(1, 2, 2024), 30);
    CHECK_EQ(near.size(), std::size_t(1));
}

TEST(customer_rules) {
    Store store;
    CHECK_EQ(store.registerCustomer("", "01000000000", "cairo").code(), ErrorCode::InvalidArgument);
    CHECK_EQ(store.registerCustomer("ali", "not-a-phone", "cairo").code(), ErrorCode::InvalidArgument);
    CHECK_EQ(store.registerCustomer("ali", "", "cairo").code(), ErrorCode::InvalidArgument);
    CHECK_EQ(store.registerCustomer("ali", "01000000000", "").code(), ErrorCode::InvalidArgument);

    const int first = store.registerCustomer("ali", "0100 000 0000", "giza").value();
    const int second = store.registerCustomer("mona", "+20 100 000 0001", "cairo").value();
    CHECK_EQ(first, 1);
    CHECK_EQ(second, 2);

    CHECK(store.authenticateCustomer(first, "ali") != nullptr);
    CHECK(store.authenticateCustomer(first, "Ali") == nullptr);
    CHECK(store.authenticateCustomer(second, "ali") == nullptr);

    CHECK(store.removeCustomer(first).ok());
    CHECK(store.authenticateCustomer(first, "ali") == nullptr);
    // The deleted id is not handed out again, so a new customer cannot inherit
    // the previous one's orders.
    const int third = store.registerCustomer("sara", "01000000002", "alex").value();
    CHECK_EQ(third, 3);
    CHECK_EQ(store.setCustomerName(999, "x").code(), ErrorCode::CustomerNotFound);
}

TEST(create_order_totals_and_stock) {
    Fixture fixture;
    const supermarket::Result<int> created =
        fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 2}, {fixture.rice, 1}});
    CHECK(created.ok());
    const supermarket::Order* order = fixture.store.order(created.value());
    CHECK(order != nullptr);
    CHECK_EQ(order->customerId, fixture.customerId);
    CHECK_EQ(order->itemCount(), 2);
    CHECK_EQ(order->unitCount(), 3);
    CHECK_EQ(order->total(), 2 * 25.5 + 60.0);
    CHECK_EQ(order->lines[0].productName, std::string("lentils"));
    CHECK_EQ(order->lines[0].unitPrice, 25.5);
    CHECK_EQ(fixture.store.product(fixture.lentils)->quantity, 38);
    CHECK_EQ(fixture.store.product(fixture.rice)->quantity, 9);
}

TEST(create_order_rejects_impossible_orders) {
    Fixture fixture;
    CHECK_EQ(fixture.store.createOrder(fixture.customerId, {}).code(), ErrorCode::EmptyOrder);
    CHECK_EQ(fixture.store.createOrder(999, {{fixture.lentils, 1}}).code(), ErrorCode::CustomerNotFound);
    CHECK_EQ(fixture.store.createOrder(fixture.customerId, {{999, 1}}).code(), ErrorCode::ProductNotFound);
    CHECK_EQ(fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 0}}).code(),
             ErrorCode::InvalidArgument);
    CHECK_EQ(fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 41}}).code(),
             ErrorCode::InsufficientStock);
    // Two lines of the same product are checked against the stock together.
    CHECK_EQ(fixture.store.createOrder(fixture.customerId, {{fixture.rice, 6}, {fixture.rice, 6}}).code(),
             ErrorCode::InsufficientStock);
    // Nothing was moved by any of the rejected attempts.
    CHECK_EQ(fixture.store.product(fixture.lentils)->quantity, 40);
    CHECK_EQ(fixture.store.product(fixture.rice)->quantity, 10);
    CHECK(fixture.store.orders().empty());
}

TEST(create_order_snapshots_the_price) {
    Fixture fixture;
    const int orderId = fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 1}}).value();
    CHECK(fixture.store.setProductPrice(fixture.lentils, 99.0).ok());
    const supermarket::Order* order = fixture.store.order(orderId);
    CHECK_EQ(order->total(), 25.5);  // the price at the time of the sale
    CHECK_EQ(order->lines[0].unitPrice, 25.5);
}

TEST(order_line_edits_keep_stock_consistent) {
    Fixture fixture;
    const int orderId = fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 5}}).value();
    CHECK_EQ(fixture.store.product(fixture.lentils)->quantity, 35);

    CHECK(fixture.store.addOrderLine(orderId, fixture.customerId, fixture.rice, 2).ok());
    CHECK_EQ(fixture.store.product(fixture.rice)->quantity, 8);
    CHECK_EQ(fixture.store.order(orderId)->itemCount(), 2);
    CHECK_EQ(fixture.store.order(orderId)->total(), 5 * 25.5 + 2 * 60.0);

    // Removing the second line returns its units to the product it came from,
    // not to whichever product happens to sit at that position.
    CHECK(fixture.store.removeOrderLine(orderId, fixture.customerId, 1).ok());
    CHECK_EQ(fixture.store.product(fixture.rice)->quantity, 10);
    CHECK_EQ(fixture.store.product(fixture.lentils)->quantity, 35);
    CHECK_EQ(fixture.store.order(orderId)->itemCount(), 1);

    CHECK(fixture.store.changeOrderLineQuantity(orderId, fixture.customerId, 0, 10).ok());
    CHECK_EQ(fixture.store.product(fixture.lentils)->quantity, 30);
    CHECK_EQ(fixture.store.order(orderId)->total(), 10 * 25.5);

    // Changing to more than the stock plus the line's own units is refused.
    CHECK_EQ(fixture.store.changeOrderLineQuantity(orderId, fixture.customerId, 0, 41).code(),
             ErrorCode::InsufficientStock);
    CHECK_EQ(fixture.store.product(fixture.lentils)->quantity, 30);
    CHECK_EQ(fixture.store.order(orderId)->lines[0].quantity, 10);

    CHECK_EQ(fixture.store.changeOrderLineQuantity(orderId, fixture.customerId, 0, 0).code(),
             ErrorCode::InvalidArgument);
    CHECK_EQ(fixture.store.removeOrderLine(orderId, fixture.customerId, 7).code(),
             ErrorCode::InvalidArgument);
}

TEST(order_line_edit_checks_ownership) {
    Fixture fixture;
    const int other = fixture.store.registerCustomer("mona", "01000000001", "cairo").value();
    const int orderId = fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 1}}).value();

    CHECK_EQ(fixture.store.addOrderLine(orderId, other, fixture.rice, 1).code(), ErrorCode::NotOwner);
    CHECK_EQ(fixture.store.removeOrderLine(orderId, other, 0).code(), ErrorCode::NotOwner);
    CHECK_EQ(fixture.store.changeOrderLineQuantity(orderId, other, 0, 1).code(), ErrorCode::NotOwner);
    CHECK_EQ(fixture.store.deleteOrder(orderId, other).code(), ErrorCode::NotOwner);
    CHECK_EQ(fixture.store.deleteOrder(999, fixture.customerId).code(), ErrorCode::OrderNotFound);
    CHECK(fixture.store.order(orderId) != nullptr);
}

TEST(deleting_an_order_returns_every_line_to_stock) {
    Fixture fixture;
    const int orderId =
        fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 4}, {fixture.rice, 3}}).value();
    CHECK_EQ(fixture.store.product(fixture.lentils)->quantity, 36);
    CHECK_EQ(fixture.store.product(fixture.rice)->quantity, 7);

    CHECK(fixture.store.deleteOrder(orderId, fixture.customerId).ok());
    CHECK_EQ(fixture.store.product(fixture.lentils)->quantity, 40);
    CHECK_EQ(fixture.store.product(fixture.rice)->quantity, 10);
    CHECK(fixture.store.orders().empty());
    CHECK_EQ(fixture.store.nextOrderId(), 1);
}

TEST(order_ids_never_collide) {
    Fixture fixture;
    const int first = fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 1}}).value();
    const int second = fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 1}}).value();
    CHECK_EQ(first, 1);
    CHECK_EQ(second, 2);
    CHECK(fixture.store.deleteOrder(first, fixture.customerId).ok());
    const int third = fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 1}}).value();
    CHECK_EQ(third, 3);
}

TEST(orders_for_a_customer_only) {
    Fixture fixture;
    const int other = fixture.store.registerCustomer("mona", "01000000001", "cairo").value();
    fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 1}});
    fixture.store.createOrder(other, {{fixture.rice, 1}});
    CHECK_EQ(fixture.store.ordersForCustomer(fixture.customerId).size(), std::size_t(1));
    CHECK_EQ(fixture.store.ordersForCustomer(other).size(), std::size_t(1));
}

TEST(reports) {
    Fixture fixture;
    fixture.store.createOrder(fixture.customerId, {{fixture.lentils, 2}, {fixture.rice, 1}});
    fixture.store.createOrder(fixture.customerId, {{fixture.rice, 3}});

    const supermarket::SalesReport sales = fixture.store.salesReport();
    CHECK_EQ(sales.orderCount, 2);
    CHECK_EQ(sales.unitsSold, 6);
    CHECK_EQ(sales.revenue, 2 * 25.5 + 4 * 60.0);

    const supermarket::OrderStatistics statistics = fixture.store.orderStatistics();
    CHECK_EQ(statistics.totalOrders, 2);
    CHECK_EQ(statistics.perCustomer.size(), std::size_t(1));
    CHECK_EQ(statistics.perCustomer[0].orderCount, 2);
    CHECK_EQ(statistics.perCustomer[0].customerName, std::string("zeyad"));
}

TEST(reports_skip_customers_without_orders) {
    Fixture fixture;
    fixture.store.registerCustomer("mona", "01000000001", "cairo");
    CHECK(fixture.store.orderStatistics().perCustomer.empty());
    CHECK_EQ(fixture.store.salesReport().revenue, 0.0);
}

TEST(admin_credentials) {
    Store store;
    CHECK(store.authenticateAdmin("admin", "1234"));
    CHECK(!store.authenticateAdmin("admin", "12345"));
    CHECK(!store.authenticateAdmin("Admin", "1234"));
}

TEST(replace_all_rejects_duplicate_identity) {
    Store store;
    supermarket::Product product;
    product.code = 1;
    product.name = "a";
    product.category = "legumes";
    product.productionDate = makeDate(1, 1, 2025);
    product.expirationDate = makeDate(1, 1, 2026);

    std::vector<supermarket::Product> products{product, product};
    CHECK_EQ(store.replaceAll(products, {}, {}).code(), ErrorCode::DuplicateCode);

    std::vector<supermarket::Customer> customers;
    customers.push_back({1, "a", "1", "c"});
    customers.push_back({1, "b", "2", "c"});
    CHECK_EQ(store.replaceAll({}, customers, {}).code(), ErrorCode::DuplicateCode);
    CHECK(store.isEmpty());
}

TEST(categories_are_the_original_eight) {
    const std::vector<supermarket::Category>& categories = Store::categories();
    CHECK_EQ(categories.size(), std::size_t(8));
    CHECK_EQ(categories[0].slug, std::string("legumes"));
    CHECK_EQ(categories[5].slug, std::string("canned"));
    CHECK_EQ(categories[7].slug, std::string("newproducts"));
    CHECK_EQ(Store::categoryDisplayName("canned"), std::string("Canned Food"));
    CHECK(Store::isKnownCategory("fish"));
    CHECK(!Store::isKnownCategory("Fish"));
}

int main() { return testing::runAll("store"); }
