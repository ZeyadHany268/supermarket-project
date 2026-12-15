// Thin command line front end over the supermarket core.
//
// This reproduces the menus and the wording of the original console program so
// the refactor can be checked against it. All the rules live in the core; this
// file only reads input, prints results and decides what to do next.

#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "supermarket/Date.hpp"
#include "supermarket/LegacyImport.hpp"
#include "supermarket/Persistence.hpp"
#include "supermarket/Store.hpp"
#include "supermarket/Types.hpp"

namespace {

using supermarket::Customer;
using supermarket::Date;
using supermarket::Order;
using supermarket::OrderLine;
using supermarket::Product;
using supermarket::Status;
using supermarket::Store;

namespace fs = std::filesystem;

constexpr int kMaxLoginAttempts = 3;
constexpr int kExpiryWindowDays = 30;
constexpr int kCategoryChoiceCount = 8;

// --------------------------------------------------------------- console glue

class Console {
public:
    explicit Console(bool interactive) : interactive_(interactive) {}

    void clear() {
        if (!interactive_) return;
        // ANSI clear instead of the Windows-only system("cls").
        std::cout << "\033[2J\033[H";
        std::cout << "\n\t\t\t\t=================================";
        std::cout << "\n\t\t\t\t    ONLINE SUPERMARKET SYSTEM";
        std::cout << "\n\t\t\t\t=================================\n\n\n";
    }

    void pause() {
        if (!interactive_) return;
        std::cout << "\nPress Enter to continue...";
        std::cout.flush();
        std::string ignored;
        if (!std::getline(std::cin, ignored)) eof_ = true;
    }

    void line(const std::string& text = std::string()) { std::cout << text << "\n"; }

    std::string askLine(const std::string& prompt) {
        std::cout << prompt;
        std::cout.flush();
        std::string answer;
        if (!std::getline(std::cin, answer)) {
            eof_ = true;
            std::cout << "\n";
            return std::string();
        }
        return answer;
    }

    bool askInt(const std::string& prompt, int& value) {
        while (true) {
            const std::string answer = askLine(prompt);
            if (eof_) return false;
            if (parseInt(answer, value)) return true;
            std::cout << "Invalid input! Please enter a whole number.\n";
        }
    }

    bool askDouble(const std::string& prompt, double& value) {
        while (true) {
            const std::string answer = askLine(prompt);
            if (eof_) return false;
            if (parseDouble(answer, value)) return true;
            std::cout << "Invalid input! Please enter a number.\n";
        }
    }

    bool askDate(const std::string& prompt, Date& value) {
        while (true) {
            const std::string answer = askLine(prompt);
            if (eof_) return false;
            if (supermarket::parseDate(answer, value)) return true;
            std::cout << "Invalid date! Use day/month/year, for example 5/3/2025.\n";
        }
    }

    bool askYesNo(const std::string& prompt) {
        while (true) {
            const std::string answer = askLine(prompt);
            if (eof_) return false;
            if (answer == "y" || answer == "Y") return true;
            if (answer == "n" || answer == "N") return false;
            std::cout << "Invalid choice. Please answer Y or N.\n";
        }
    }

    // Reads day / month / year on three prompts, the way the old code did.
    bool askDayMonthYear(const std::string& dayPrompt, const std::string& monthPrompt,
                         const std::string& yearPrompt, Date& value) {
        int day = 0, month = 0, year = 0;
        if (!askInt(dayPrompt, day)) return false;
        if (!askInt(monthPrompt, month)) return false;
        if (!askInt(yearPrompt, year)) return false;
        value.day = day;
        value.month = month;
        value.year = year;
        return true;
    }

    bool eof() const { return eof_; }
    bool interactive() const { return interactive_; }

private:
    static bool parseInt(const std::string& text, int& value) {
        const std::string trimmed = trim(text);
        if (trimmed.empty()) return false;
        char* end = nullptr;
        const long parsed = std::strtol(trimmed.c_str(), &end, 10);
        if (end == nullptr || *end != '\0') return false;
        if (parsed < -2000000000L || parsed > 2000000000L) return false;
        value = static_cast<int>(parsed);
        return true;
    }

    static bool parseDouble(const std::string& text, double& value) {
        const std::string trimmed = trim(text);
        if (trimmed.empty()) return false;
        char* end = nullptr;
        const double parsed = std::strtod(trimmed.c_str(), &end);
        if (end == nullptr || *end != '\0') return false;
        value = parsed;
        return true;
    }

    static std::string trim(const std::string& text) {
        std::size_t begin = 0;
        std::size_t end = text.size();
        auto isSpace = [](char c) {
            return c == ' ' || c == '\t' || c == '\r' || c == '\n';
        };
        while (begin < end && isSpace(text[begin])) ++begin;
        while (end > begin && isSpace(text[end - 1])) --end;
        return text.substr(begin, end - begin);
    }

    bool interactive_ = true;
    bool eof_ = false;
};

// ------------------------------------------------------------------- session

struct Session {
    Store store;
    fs::path dataFile;
    fs::path legacyDir;
    bool interactive = true;
    int currentCustomerId = 0;  // replaces the old global loginId
    bool saveFailed = false;
};

void persist(Session& session) {
    const Status status = supermarket::persistence::save(session.store, session.dataFile);
    if (!status.ok()) {
        session.saveFailed = true;
        std::cerr << "ERROR: " << status.message() << "\n";
    }
}

std::string money(double value) {
    std::ostringstream buffer;
    buffer << std::fixed << std::setprecision(2) << value;
    return buffer.str();
}

void printDivider(const std::string& character = "============================================") {
    std::cout << character << "\n";
}

void printTitle(const std::string& title) {
    std::cout << "\n";
    printDivider();
    std::cout << "          " << title << "\n";
    printDivider();
}

// ------------------------------------------------------------------- display

void displayProducts(const Store& store, const std::string& slug) {
    std::cout << "\n============================================\n";
    std::cout << "\t\t" << Store::categoryDisplayName(slug) << "\n";
    std::cout << "============================================\n";
    std::cout << std::left << std::setw(10) << "Code" << std::setw(25) << "Product Name" << std::setw(10)
              << "Price" << "\n";
    std::cout << "--------------------------------------------\n";
    const std::vector<const Product*> items = store.productsInCategory(slug);
    if (items.empty()) {
        std::cout << "(no products in this category)\n";
    }
    for (const Product* item : items) {
        std::cout << std::setw(10) << item->code << std::setw(25) << item->name << std::setw(10)
                  << money(item->price) << "\n";
    }
    std::cout << "============================================\n";
    std::cout << std::right;
}

void viewAllProducts(const Store& store) {
    std::cout << "\n==================================================\n";
    std::cout << "               ALL PRODUCTS LISTING\n";
    std::cout << "==================================================\n";
    for (const supermarket::Category& category : Store::categories()) {
        displayProducts(store, category.slug);
    }
}

void reviewOrder(const Order& order) {
    std::cout << "\n============================================\n";
    std::cout << "          Order Details (ID: " << order.id << ")\n";
    std::cout << "============================================\n";
    if (order.lines.empty()) {
        std::cout << "No items in this order.\n";
        std::cout << "--------------------------------------------\n";
        return;
    }
    std::cout << "\nCurrent Order Items:";
    std::cout << "\n--------------------------------------------------------\n";
    std::cout << std::left << std::setw(20) << "Product Name" << std::setw(15) << "Price" << std::setw(10)
              << "Quantity" << "\n";
    std::cout << "----------------------------------------------------\n";
    int index = 1;
    for (const OrderLine& line : order.lines) {
        std::cout << std::left << index++ << "-" << std::setw(20) << line.productName << std::setw(15)
                  << money(line.unitPrice) << std::setw(10) << line.quantity << "\n";
    }
    std::cout << "--------------------------------------------------------\n";
    std::cout << "The Total Price is: " << money(order.total()) << "\n";
    std::cout << std::right;
}

void showOrderSummary(const Order& order) {
    std::cout << "\n--------------------------------------------------\n";
    std::cout << "Order ID: " << order.id << "\n";
    std::cout << "Total Price: " << money(order.total()) << " EGP\n";
    std::cout << "Number of Items: " << order.itemCount() << "\n";
    std::cout << "Items in this order:\n";
    std::cout << "----------------------------------------------------\n";
    std::cout << std::left << std::setw(20) << "Product Name" << std::setw(15) << "Price" << std::setw(10)
              << "Quantity" << "\n";
    std::cout << "----------------------------------------------------\n";
    for (const OrderLine& line : order.lines) {
        std::cout << std::left << std::setw(20) << line.productName << std::setw(15)
                  << money(line.unitPrice) << std::setw(10) << line.quantity << "\n";
    }
    std::cout << "---------------------------------------------------\n";
    std::cout << std::right;
}

void viewMyOrders(const Session& session) {
    std::cout << "\n============================================\n";
    std::cout << "          My Orders\n";
    std::cout << "============================================\n";
    const std::vector<const Order*> orders = session.store.ordersForCustomer(session.currentCustomerId);
    if (orders.empty()) {
        std::cout << "No orders found for your account.\n";
        std::cout << "--------------------------------------------\n";
    } else {
        for (const Order* order : orders) showOrderSummary(*order);
    }
    std::cout << "============================================\n";
}

void showCustomerProfile(const Session& session) {
    const Customer* person = session.store.customer(session.currentCustomerId);
    if (person == nullptr) return;
    std::cout << "\n============================================\n";
    std::cout << "          My Profile\n";
    std::cout << "============================================\n";
    std::cout << "ID: " << person->id << "\n";
    std::cout << "Name: " << person->name << "\n";
    std::cout << "Location: " << person->location << "\n";
    std::cout << "Phone: " << person->phone << "\n";
    std::cout << "--------------------------------------------\n";
}

void displayWelcomeMessage(const Session& session) {
    const Customer* person = session.store.customer(session.currentCustomerId);
    if (person == nullptr) return;
    std::cout << "\n============================================\n";
    std::cout << "          Welcome to Supermarket System\n";
    std::cout << "============================================\n";
    std::cout << "Welcome back, " << person->name << "!\n";
    std::cout << "~Phone: " << person->phone << "\n";
    std::cout << "~Address: " << person->location << "\n";
    std::cout << "--------------------------------------------\n";
    std::cout << "You have made " << session.store.ordersForCustomer(person->id).size()
              << " order(s) so far.\n";
    std::cout << "Thank you for shopping with us!\n";
    std::cout << "============================================\n";
}

// -------------------------------------------------------------- shared menus

void printCategoryChoices() {
    std::cout << "Available Categories:\n";
    std::cout << "1. Legumes\n";
    std::cout << "2. Rice\n";
    std::cout << "3. Fish\n";
    std::cout << "4. Sauces\n";
    std::cout << "5. Sweets\n";
    std::cout << "6. Canned Food\n";
    std::cout << "7. Cleaning Products\n";
    std::cout << "8. New Products\n";
    std::cout << "--------------------------------------------\n";
}

std::string categorySlugForChoice(int choice) {
    const std::vector<supermarket::Category>& categories = Store::categories();
    if (choice < 1 || choice > static_cast<int>(categories.size())) return std::string();
    return categories[static_cast<std::size_t>(choice - 1)].slug;
}

void browseByCategory(Session& session, Console& console) {
    while (true) {
        console.clear();
        printTitle("Browse Products by Category");
        printCategoryChoices();
        int choice = 0;
        if (!console.askInt("Enter your choice (1-8): ", choice)) return;
        const std::string slug = categorySlugForChoice(choice);
        if (slug.empty()) {
            std::cout << "Invalid choice! Please select a number from 1 to 8.\n";
            continue;
        }
        displayProducts(session.store, slug);
        if (!console.askYesNo("\nWould you like to view another category? (Y/N): ")) return;
    }
}

void filterProductsByPrice(Session& session, Console& console) {
    console.clear();
    printTitle("Filter Products by Price");
    double minPrice = 0.0, maxPrice = 0.0;
    if (!console.askDouble("Enter minimum price: ", minPrice)) return;
    if (!console.askDouble("Enter maximum price: ", maxPrice)) return;
    if (minPrice > maxPrice) {
        std::cout << "Minimum price is greater than the maximum, so the range is empty.\n";
    }
    std::cout << "\nProducts within price range " << money(minPrice) << " to " << money(maxPrice) << ":\n";
    std::cout << std::left << std::setw(10) << "Code" << std::setw(25) << "Name" << std::setw(15)
              << "Price (EGP)" << "\n";
    std::cout << "--------------------------------------------\n";
    const std::vector<const Product*> items = session.store.productsInPriceRange(minPrice, maxPrice);
    for (const Product* item : items) {
        std::cout << std::setw(10) << item->code << std::setw(25) << item->name << std::setw(15)
                  << money(item->price) << "\n";
    }
    if (items.empty()) std::cout << "No products found in this price range.\n";
    std::cout << "============================================\n";
    std::cout << std::right;
    console.pause();
}

void searchProduct(Session& session, Console& console) {
    console.clear();
    printTitle("Search for a Product");
    const std::string name = console.askLine("Enter the product name to search: ");
    if (console.eof()) return;
    const Product* found = session.store.productByName(name);
    if (found == nullptr) {
        std::cout << "Product not found.\n";
    } else {
        std::cout << "Product found:\n";
        std::cout << "Code: " << found->code << "\n";
        std::cout << "Name: " << found->name << "\n";
        std::cout << "Price: " << money(found->price) << "\n";
        std::cout << "Quantity: " << found->quantity << "\n";
    }
    console.pause();
}

void productDetails(Session& session, Console& console) {
    while (true) {
        viewAllProducts(session.store);
        std::cout << "\n ***************************************************************\n";
        std::cout << "Please enter the product code to know the information about it\n";
        int code = 0;
        if (!console.askInt("Product code: ", code)) return;
        const Product* item = session.store.product(code);
        if (item == nullptr) {
            std::cout << "Invalid product code\n";
        } else {
            std::cout << std::left << std::setw(8) << "Code" << std::setw(20) << "Name" << std::setw(20)
                      << "Production Date" << std::setw(20) << "Expiration Date" << std::setw(10)
                      << "Price" << "\n";
            std::cout << std::setw(8) << item->code << std::setw(20) << item->name << std::setw(20)
                      << supermarket::formatDate(item->productionDate) << std::setw(20)
                      << supermarket::formatDate(item->expirationDate) << std::setw(10)
                      << money(item->price) << "\n";
            std::cout << "Quantity in stock: " << item->quantity << "\n";
            std::cout << "Category: " << Store::categoryDisplayName(item->category) << "\n";
            std::cout << std::right;
        }
        if (!console.askYesNo("Do you want to know the information about another product?(Y/N)")) return;
    }
}

// ------------------------------------------------------------- customer flow

void createOrderFlow(Session& session, Console& console) {
    console.clear();
    printTitle("Create a New Order");
    viewAllProducts(session.store);

    std::vector<Store::OrderRequest> requests;
    std::map<int, int> pending;  // productCode -> units already chosen in this order
    while (true) {
        int code = 0;
        if (!console.askInt("Enter the code of the chosen product (enter 0 to finish order): ", code)) return;
        if (code == 0) break;
        const Product* item = session.store.product(code);
        if (item == nullptr) {
            std::cout << "Invalid product code! Please use one of the codes listed above.\n";
            continue;
        }
        if (item->quantity == 0) {
            std::cout << "Sorry, this product isn't available right now! \n";
            continue;
        }
        int quantity = 0;
        if (!console.askInt("Enter quantity: ", quantity)) return;
        if (quantity <= 0) {
            std::cout << "Invalid quantity!, you must enter a positive number\n";
            continue;
        }
        const int alreadyChosen = pending[item->code];
        if (item->quantity - alreadyChosen < quantity) {
            std::cout << "Not enough quantity available! Only " << (item->quantity - alreadyChosen)
                      << " available.\n";
            continue;
        }
        requests.push_back({item->code, quantity});
        pending[item->code] = alreadyChosen + quantity;
    }

    if (requests.empty()) {
        std::cout << "No products were chosen, so no order was created.\n";
        return;
    }

    const supermarket::Result<int> created =
        session.store.createOrder(session.currentCustomerId, requests);
    if (!created.ok()) {
        std::cout << created.message() << "\n";
        return;
    }
    std::cout << "Your order has been successfully recieved\n";
    if (const Order* order = session.store.order(created.value())) reviewOrder(*order);
    persist(session);
}

int selectOwnOrder(Session& session, Console& console) {
    if (session.store.ordersForCustomer(session.currentCustomerId).empty()) {
        std::cout << "\nNo orders exist yet.\n";
        return -1;
    }
    int selectedId = 0;
    if (!console.askInt("\nEnter the Order ID you want to select: ", selectedId)) return -1;
    const Order* order = session.store.order(selectedId);
    if (order == nullptr || order->customerId != session.currentCustomerId) {
        std::cout << "\nInvalid Order ID \n";
        return -1;
    }
    return selectedId;
}

void modifyOrderFlow(Session& session, Console& console, int orderId) {
    while (true) {
        console.clear();
        printTitle("Modify Order (ID: " + std::to_string(orderId) + ")");
        const Order* current = session.store.order(orderId);
        if (current == nullptr) {
            std::cout << "That order no longer exists.\n";
            return;
        }
        reviewOrder(*current);
        std::cout << "What would you like to do?\n";
        std::cout << "--------------------------------------------\n";
        std::cout << "1. Add an item\n";
        std::cout << "2. Remove an item\n";
        std::cout << "3. Change quantity of an item\n";
        std::cout << "4. Exit modifying\n";
        std::cout << "--------------------------------------------\n";
        int choice = 0;
        if (!console.askInt("Enter your choice (1-4): ", choice)) return;

        if (choice == 1) {
            viewAllProducts(session.store);
            int code = 0;
            if (!console.askInt("\n--------------------------------------------\nEnter the product code: ",
                                code)) {
                return;
            }
            int quantity = 0;
            if (!console.askInt("Enter quantity: ", quantity)) return;
            const Status status =
                session.store.addOrderLine(orderId, session.currentCustomerId, code, quantity);
            if (!status.ok()) {
                std::cout << status.message() << "\n";
                console.pause();
                continue;
            }
            std::cout << "Your order has been successfully modified \n";
            if (const Order* updated = session.store.order(orderId)) reviewOrder(*updated);
            persist(session);
            continue;
        }
        if (choice == 2) {
            int itemNumber = 0;
            if (!console.askInt("Enter the number of the item to remove: ", itemNumber)) return;
            const Status status = session.store.removeOrderLine(
                orderId, session.currentCustomerId, static_cast<std::size_t>(itemNumber - 1));
            if (!status.ok()) {
                std::cout << status.message() << "\n";
                continue;
            }
            const Order* updated = session.store.order(orderId);
            std::cout << "\n============================================\n";
            std::cout << "Item removed successfully!\n";
            std::cout << "Total Price: " << money(updated->total()) << " EGP\n";
            std::cout << "============================================\n";
            persist(session);
            continue;
        }
        if (choice == 3) {
            int itemNumber = 0;
            if (!console.askInt("Which product you want to change its quantity?:", itemNumber)) return;
            const Order* order = session.store.order(orderId);
            if (order == nullptr || itemNumber < 1 || itemNumber > order->itemCount()) {
                std::cout << "Invalid product number!\n";
                continue;
            }
            const std::string name = order->lines[static_cast<std::size_t>(itemNumber - 1)].productName;
            int newQuantity = 0;
            if (!console.askInt("Enter new quantity for " + name + ":", newQuantity)) return;
            const Status status = session.store.changeOrderLineQuantity(
                orderId, session.currentCustomerId, static_cast<std::size_t>(itemNumber - 1), newQuantity);
            if (!status.ok()) {
                std::cout << status.message() << "\n";
                continue;
            }
            const Order* updated = session.store.order(orderId);
            std::cout << "\n============================================\n";
            std::cout << "Quantity updated successfully!\n";
            std::cout << "Total Price: " << money(updated->total()) << " EGP\n";
            std::cout << "============================================\n";
            persist(session);
            continue;
        }
        if (choice == 4) {
            std::cout << "Modifying cancelled!\n";
            return;
        }
        std::cout << "Invalid choice! Please select a number from 1 to 4.\n";
        std::cout << "--------------------------------------------\n";
    }
}

void deleteOrderFlow(Session& session, Console& console) {
    console.clear();
    printTitle("Delete an Order");
    if (session.store.ordersForCustomer(session.currentCustomerId).empty()) {
        std::cout << "No orders exist to delete.\n";
        return;
    }
    viewMyOrders(session);
    int orderId = 0;
    if (!console.askInt("\n--------------------------------------------\nEnter the Order ID to delete: ",
                        orderId)) {
        return;
    }
    const Order* order = session.store.order(orderId);
    if (order == nullptr || order->customerId != session.currentCustomerId) {
        std::cout << "Order not found or you don't have permission to delete this order.\n";
        std::cout << "--------------------------------------------\n";
        return;
    }
    if (!console.askYesNo("Are you sure you want to delete Order ID " + std::to_string(orderId) +
                          "? (Y/N): ")) {
        return;
    }
    const Status status = session.store.deleteOrder(orderId, session.currentCustomerId);
    if (!status.ok()) {
        std::cout << status.message() << "\n";
        return;
    }
    std::cout << "\n============================================\n";
    std::cout << "Order ID " << orderId << " deleted successfully!\n";
    std::cout << "============================================\n";
    persist(session);
}

void updateProfile(Session& session, Console& console) {
    printTitle("Update Profile");
    while (true) {
        showCustomerProfile(session);
        std::cout << "What do you want to change ?\n";
        std::cout << "1. Name \n";
        std::cout << "2. Location\n";
        std::cout << "3. Phone Number\n";
        std::cout << "4. cancel\n";
        int choice = 0;
        if (!console.askInt("~Enter Your choise : ", choice)) return;

        Status status = Status::success();
        if (choice == 1) {
            const std::string name = console.askLine("New Name: ");
            if (console.eof()) return;
            status = session.store.setCustomerName(session.currentCustomerId, name);
        } else if (choice == 2) {
            const std::string location = console.askLine("New Location: ");
            if (console.eof()) return;
            status = session.store.setCustomerLocation(session.currentCustomerId, location);
        } else if (choice == 3) {
            const std::string phone = console.askLine("New Phone Number: ");
            if (console.eof()) return;
            status = session.store.setCustomerPhone(session.currentCustomerId, phone);
        } else if (choice == 4) {
            std::cout << "cancel\n";
            return;
        } else {
            std::cout << "Ivaled choice chose number from 1~4 \n";
            continue;
        }
        if (!status.ok()) {
            std::cout << status.message() << "\n";
            continue;
        }
        persist(session);
        std::cout << "\n============================================\n";
        std::cout << "Profile updated successfully!\n";
        std::cout << "--------------------------------------------\n";
    }
}

void customerDashboard(Session& session, Console& console);

void registerCustomer(Session& session, Console& console) {
    printTitle("Register New Customer");
    std::cout << "Please enter your information:\n";
    std::cout << "--------------------------------------------\n";
    const std::string name = console.askLine("Name: ");
    if (console.eof()) return;
    const std::string location = console.askLine("Location: ");
    if (console.eof()) return;
    const std::string phone = console.askLine("Phone Number: ");
    if (console.eof()) return;

    const supermarket::Result<int> created = session.store.registerCustomer(name, phone, location);
    if (!created.ok()) {
        std::cout << created.message() << "\n";
        std::cout << "Registration failed. Please try again from the main menu.\n";
        return;
    }
    session.currentCustomerId = created.value();
    std::cout << "\n============================================\n";
    std::cout << "Registration successful!\n";
    std::cout << "Your Customer ID is: " << created.value() << "\n";
    std::cout << "Please remember this ID for future logins.\n";
    std::cout << "--------------------------------------------\n";
    showCustomerProfile(session);
    console.pause();
    persist(session);
    console.clear();
    customerDashboard(session, console);
}

void customerLogin(Session& session, Console& console) {
    int attempts = 0;
    while (attempts < kMaxLoginAttempts) {
        printTitle("Customer Login");
        std::cout << "Please enter your credentials:\n";
        int id = 0;
        if (!console.askInt("Customer ID: ", id)) return;
        const std::string name = console.askLine("Name: ");
        if (console.eof()) return;

        const Customer* person = session.store.authenticateCustomer(id, name);
        if (person != nullptr) {
            std::cout << "\n--------------------------------------------\n";
            std::cout << "Login Successful!\n";
            session.currentCustomerId = person->id;
            displayWelcomeMessage(session);
            console.pause();
            console.clear();
            customerDashboard(session, console);
            return;
        }
        ++attempts;
        std::cout << "\nLogin failed! Invalid name or ID.\n";
        std::cout << "Attempts remaining: " << (kMaxLoginAttempts - attempts) << "\n";
        std::cout << "--------------------------------------------\n";
        if (attempts < kMaxLoginAttempts) {
            console.pause();
        } else {
            std::cout << "Maximum login attempts reached. Returning to main menu...\n";
            std::cout << "============================================\n";
            console.pause();
            return;
        }
    }
}

void customerDashboard(Session& session, Console& console) {
    while (true) {
        console.clear();
        printTitle("Customer Dashboard");
        std::cout << "What would you like to do?\n";
        std::cout << "1. Browse All Products\n";
        std::cout << "2. Browse Products by Category\n";
        std::cout << "3. Filter Products by Price\n";
        std::cout << "4. Search for a Product\n";
        std::cout << "5. View Product Details\n";
        std::cout << "6. Create a New Order\n";
        std::cout << "7. View My Orders\n";
        std::cout << "8. View a Specific Order\n";
        std::cout << "9. Modify an Order\n";
        std::cout << "10. Delete an Order\n";
        std::cout << "11. Update My Profile\n";
        std::cout << "12. View My Profile\n";
        std::cout << "13. Logout\n";
        std::cout << "--------------------------------------------\n";
        int choice = 0;
        if (!console.askInt("Enter your choice (1-13): ", choice)) return;

        switch (choice) {
            case 1:
                console.clear();
                viewAllProducts(session.store);
                console.pause();
                break;
            case 2:
                browseByCategory(session, console);
                break;
            case 3:
                filterProductsByPrice(session, console);
                break;
            case 4:
                searchProduct(session, console);
                break;
            case 5:
                console.clear();
                productDetails(session, console);
                console.pause();
                break;
            case 6:
                createOrderFlow(session, console);
                console.pause();
                break;
            case 7:
                console.clear();
                viewMyOrders(session);
                console.pause();
                break;
            case 8: {
                console.clear();
                const int orderId = selectOwnOrder(session, console);
                if (orderId != -1) {
                    if (const Order* order = session.store.order(orderId)) reviewOrder(*order);
                }
                console.pause();
                break;
            }
            case 9: {
                console.clear();
                const int orderId = selectOwnOrder(session, console);
                if (orderId != -1) modifyOrderFlow(session, console, orderId);
                console.pause();
                break;
            }
            case 10:
                deleteOrderFlow(session, console);
                console.pause();
                break;
            case 11:
                console.clear();
                updateProfile(session, console);
                console.pause();
                break;
            case 12:
                console.clear();
                showCustomerProfile(session);
                console.pause();
                break;
            case 13:
                if (!console.askYesNo("Are you sure you want to logout? (Y/N): ")) return;
                session.currentCustomerId = 0;
                std::cout << "\n Logged out successfully!\n";
                std::cout << "Thank you for using the Online Supermarket System.\n";
                std::cout << "Redirecting to main menu...\n";
                std::cout << "--------------------------------------------\n";
                return;
            default:
                std::cout << "Invalid choice. Please try again.\n";
                console.pause();
                break;
        }
    }
}

// ---------------------------------------------------------------- admin flow

void addProductFlow(Session& session, Console& console) {
    console.clear();
    printTitle("Add a New Product");
    printCategoryChoices();
    int choice = 0;
    if (!console.askInt("Enter your choice (1-8): ", choice)) return;
    const std::string slug = categorySlugForChoice(choice);
    if (slug.empty()) {
        std::cout << "Invalid choice! Please select a number from 1 to 8.\n";
        return;
    }

    supermarket::ProductInput input;
    input.category = slug;
    input.name = console.askLine("Enter product name: ");
    if (console.eof()) return;
    if (!console.askDouble("Enter product price: ", input.price)) return;
    if (!console.askInt("Enter product quantity: ", input.quantity)) return;
    std::cout << "Enter new product production date:\n ";
    if (!console.askDayMonthYear("~Day:", "~month:", "~year:", input.productionDate)) return;
    std::cout << "Enter new product expiration date:\n ";
    if (!console.askDayMonthYear("~Day:", "~month:", "~year:", input.expirationDate)) return;

    const supermarket::Result<int> created = session.store.addProduct(input);
    if (!created.ok()) {
        std::cout << created.message() << "\n";
        std::cout << "The product was not added.\n";
        return;
    }
    std::cout << "\n============================================\n";
    std::cout << "Product added successfully! (Code: " << created.value() << ")\n";
    std::cout << "============================================\n";
    persist(session);
}

void editProductFlow(Session& session, Console& console) {
    console.clear();
    printTitle("Edit a Product");
    viewAllProducts(session.store);
    int code = 0;
    if (!console.askInt("Enter the product code to edit: ", code)) return;
    const Product* found = session.store.product(code);
    if (found == nullptr) {
        std::cout << "Invalid product code!\n";
        return;
    }

    while (true) {
        console.clear();
        printTitle("Editing Product: " + found->name);
        std::cout << "1. Edit Name\n";
        std::cout << "2. Edit Price\n";
        std::cout << "3. Edit Quantity\n";
        std::cout << "4. Edit Production Date\n";
        std::cout << "5. Edit Expiration Date\n";
        std::cout << "6. Exit Editing\n";
        std::cout << "--------------------------------------------\n";
        int choice = 0;
        if (!console.askInt("Enter your choice (1-6): ", choice)) return;

        Status status = Status::success();
        if (choice == 1) {
            const std::string name = console.askLine("Enter new product name: ");
            if (console.eof()) return;
            status = session.store.setProductName(code, name);
            if (status.ok()) std::cout << "Name updated successfully.\n";
        } else if (choice == 2) {
            double price = 0.0;
            if (!console.askDouble("Enter new product price: ", price)) return;
            status = session.store.setProductPrice(code, price);
            if (status.ok()) std::cout << "Price updated successfully.\n";
        } else if (choice == 3) {
            int quantity = 0;
            if (!console.askInt("Enter new product quantity: ", quantity)) return;
            status = session.store.setProductQuantity(code, quantity);
            if (status.ok()) std::cout << "Quantity updated successfully.\n";
        } else if (choice == 4) {
            Date date;
            std::cout << "Enter new product production date:\n ";
            if (!console.askDayMonthYear("~Day:", "~month:", "~year:", date)) return;
            status = session.store.setProductProductionDate(code, date);
            if (status.ok()) std::cout << "Production date updated successfully.\n";
        } else if (choice == 5) {
            Date date;
            std::cout << "Enter new product expiration date:\n ";
            if (!console.askDayMonthYear("~Day:", "~month:", "~year:", date)) return;
            status = session.store.setProductExpirationDate(code, date);
            if (status.ok()) std::cout << "Expiration date updated successfully.\n";
        } else if (choice == 6) {
            std::cout << "============================================\n";
            std::cout << "~Exit Editing\n";
            std::cout << "Product updated successfully.\n";
            std::cout << "============================================\n";
            return;
        } else {
            std::cout << "Invaled choice!\n";
            console.pause();
            continue;
        }
        if (!status.ok()) {
            std::cout << status.message() << "\n";
        } else {
            persist(session);
        }
        console.pause();
    }
}

void deleteProductFlow(Session& session, Console& console) {
    console.clear();
    printTitle("Delete a Product");
    viewAllProducts(session.store);
    int code = 0;
    if (!console.askInt("Enter the product code to delete: ", code)) return;
    const Status status = session.store.removeProduct(code);
    if (!status.ok()) {
        std::cout << status.message() << "\n";
        return;
    }
    std::cout << "\n============================================\n";
    std::cout << "Product deleted successfully!\n";
    std::cout << "============================================\n";
    persist(session);
}

void restockFlow(Session& session, Console& console) {
    console.clear();
    printTitle("Restock Product");
    viewAllProducts(session.store);
    int code = 0, amount = 0;
    if (!console.askInt("Enter product code to restock: ", code)) return;
    if (!console.askInt("Enter quantity to add: ", amount)) return;
    const Status status = session.store.restockProduct(code, amount);
    if (!status.ok()) {
        std::cout << status.message() << "\n";
        return;
    }
    const Product* item = session.store.product(code);
    std::cout << "\n============================================\n";
    std::cout << "Product " << item->name << " restocked successfully!\n";
    std::cout << "New quantity: " << item->quantity << "\n";
    std::cout << "============================================\n";
    persist(session);
}

void lowStockReport(Session& session, Console& console) {
    console.clear();
    printTitle("Low Stock Products");
    int threshold = 0;
    if (!console.askInt("Enter quantity to view products have quantity less than it! ", threshold)) return;
    const std::vector<const Product*> items = session.store.productsBelowStock(threshold);
    std::cout << std::left << std::setw(5) << "Code" << std::setw(20) << "Product Name" << std::setw(10)
              << "Price" << std::setw(10) << "Quantity" << "\n";
    std::cout << "----------------------------------------------------\n";
    for (const Product* item : items) {
        std::cout << std::setw(5) << item->code << std::setw(20) << item->name << std::setw(10)
                  << money(item->price) << std::setw(10) << item->quantity << "\n";
    }
    if (items.empty()) std::cout << "No products have stock below " << threshold << ".\n";
    std::cout << "============================================\n";
    std::cout << std::right;
}

void nearExpiryReport(Session& session, Console& console) {
    console.clear();
    printTitle("Products Nearing Expiry");
    Date today;
    std::cout << "Enter current date : \n";
    if (!console.askDayMonthYear("~Day : ", "Month : ", "Year : ", today)) return;
    if (!supermarket::isValidDate(today)) {
        std::cout << "Invalid date. The report needs a real calendar date.\n";
        return;
    }
    const std::vector<const Product*> items =
        session.store.productsNearingExpiry(today, kExpiryWindowDays);
    std::cout << "\nProducts Nearing Expiry within " << kExpiryWindowDays << " days:\n";
    std::cout << std::left << std::setw(10) << "Code" << std::setw(25) << "Name" << std::setw(15)
              << "Expiration Date" << "\n";
    std::cout << "--------------------------------------------\n";
    for (const Product* item : items) {
        std::cout << std::setw(10) << item->code << std::setw(25) << item->name << std::setw(15)
                  << supermarket::formatDate(item->expirationDate) << "\n";
    }
    if (items.empty()) std::cout << "No products are nearing expiry.\n";
    std::cout << "============================================\n";
    std::cout << std::right;
}

void salesReportFlow(Session& session, Console& console) {
    console.clear();
    printTitle("Sales Report");
    const supermarket::SalesReport report = session.store.salesReport();
    std::cout << "Total Orders: " << report.orderCount << "\n";
    std::cout << "Total Products Sold" << ": " << report.unitsSold << "\n";
    std::cout << "Total Revenue : " << money(report.revenue) << " EGP\n";
}

void viewAllCustomersFlow(Session& session, Console& console) {
    console.clear();
    printTitle("All Registered Customers");
    if (session.store.customers().empty()) {
        std::cout << "No customers registered yet.\n";
    }
    for (const Customer& person : session.store.customers()) {
        std::cout << "ID: " << person.id << "\n";
        std::cout << "Name: " << person.name << "\n";
        std::cout << "Phone number : " << person.phone << "\n";
        std::cout << "Location: " << person.location << "\n";
        std::cout << "--------------------------------------------\n";
    }
    std::cout << "============================================\n";
}

void deleteCustomerFlow(Session& session, Console& console) {
    viewAllCustomersFlow(session, console);
    int id = 0;
    if (!console.askInt("Enter the Customer ID to delete: ", id)) return;
    const Status status = session.store.removeCustomer(id);
    if (!status.ok()) {
        std::cout << status.message() << "\n";
        return;
    }
    std::cout << "\n============================================\n";
    std::cout << "Customer ID " << id << " deleted successfully!\n";
    std::cout << "============================================\n";
    persist(session);
}

void ordersStatisticsFlow(Session& session, Console& console) {
    console.clear();
    printTitle("Orders Statistics");
    const supermarket::OrderStatistics statistics = session.store.orderStatistics();
    std::cout << "Total Orders: " << statistics.totalOrders << "\n";
    std::cout << "\nOrders per Customer:\n";
    std::cout << std::left << std::setw(10) << "ID" << std::setw(20) << "Name" << std::setw(10)
              << "Orders\n";
    std::cout << "--------------------------------------------\n";
    for (const supermarket::CustomerOrderCount& row : statistics.perCustomer) {
        std::cout << std::setw(10) << row.customerId << std::setw(20) << row.customerName << std::setw(10)
                  << row.orderCount << "\n";
    }
    std::cout << "============================================\n";
    std::cout << std::right;
}

void customerSearchFlow(Session& session, Console& console) {
    console.clear();
    std::cout << "---------------------------------------------\n";
    std::cout << "How do you search for a customer ?\n";
    std::cout << "1. By name \n";
    std::cout << "2. By id \n";
    std::cout << "---------------------------------------------\n";
    int choice = 0;
    if (!console.askInt("~Enter your choice : ", choice)) return;

    std::vector<const Customer*> matches;
    if (choice == 1) {
        const std::string name = console.askLine("-Enter the name : ");
        if (console.eof()) return;
        matches = session.store.customersByName(name);
    } else if (choice == 2) {
        int id = 0;
        if (!console.askInt("-Enter the id : ", id)) return;
        if (const Customer* person = session.store.customer(id)) matches.push_back(person);
    } else {
        std::cout << "Invalid choice \n";
        return;
    }

    if (matches.empty()) {
        std::cout << "No customer found.\n";
        return;
    }
    for (const Customer* person : matches) {
        std::cout << "---------------------------------------------\n";
        std::cout << "             custmer data \n";
        std::cout << "---------------------------------------------\n";
        std::cout << "\n~Id : " << person->id;
        std::cout << "\n~Name : " << person->name;
        std::cout << "\n~Phone Number : " << person->phone;
        std::cout << "\n~Location : " << person->location;
        std::cout << "\n---------------------------------------------\n";
    }
    if (!console.askYesNo("Do you want to display customer orders?(y/n) : ")) return;
    // Shows the selected customer's orders without moving the session's login.
    const Customer* person = matches.front();
    const std::vector<const Order*> orders = session.store.ordersForCustomer(person->id);
    if (orders.empty()) {
        std::cout << "No orders found for this customer.\n";
        return;
    }
    for (const Order* order : orders) showOrderSummary(*order);
}

void adminMenu(Session& session, Console& console) {
    while (true) {
        console.clear();
        printTitle("Admin Control Panel");
        std::cout << "Available Actions:\n";
        std::cout << "1. View All Products\n";
        std::cout << "2. Add New Product\n";
        std::cout << "3. Edit Product Details\n";
        std::cout << "4. Delete Product\n";
        std::cout << "5. Search for Product\n";
        std::cout << "6. Generate Sales Report\n";
        std::cout << "7. View Products Nearing Expiry\n";
        std::cout << "8. Restock Product Inventory\n";
        std::cout << "9. View Low Stock Products\n";
        std::cout << "10. Search for customer\n";
        std::cout << "11. View All Customers\n";
        std::cout << "12. Delete Customer\n";
        std::cout << "13. orders Statistics\n";
        std::cout << "14. Exit to Main Menu\n";
        std::cout << "--------------------------------------------\n";
        int choice = 0;
        if (!console.askInt("Enter your choice (1-14): ", choice)) return;

        switch (choice) {
            case 1:
                console.clear();
                viewAllProducts(session.store);
                console.pause();
                break;
            case 2: addProductFlow(session, console); console.pause(); break;
            case 3: editProductFlow(session, console); break;
            case 4: deleteProductFlow(session, console); console.pause(); break;
            case 5: searchProduct(session, console); break;
            case 6: salesReportFlow(session, console); console.pause(); break;
            case 7: nearExpiryReport(session, console); console.pause(); break;
            case 8: restockFlow(session, console); console.pause(); break;
            case 9: lowStockReport(session, console); console.pause(); break;
            case 10: customerSearchFlow(session, console); console.pause(); break;
            case 11: viewAllCustomersFlow(session, console); console.pause(); break;
            case 12: deleteCustomerFlow(session, console); console.pause(); break;
            case 13: ordersStatisticsFlow(session, console); console.pause(); break;
            case 14:
                if (console.askYesNo("Are you sure you want to exit? (Y/N): ")) return;
                break;
            default:
                std::cout << "Invalid choice. Try again.\n";
                console.pause();
                break;
        }
    }
}

bool adminLogin(Session& session, Console& console) {
    printTitle("Admin Login");
    const std::string user = console.askLine("Enter admin username: ");
    if (console.eof()) return false;
    const std::string password = console.askLine("Enter admin password: ");
    if (console.eof()) return false;
    if (session.store.authenticateAdmin(user, password)) {
        std::cout << "\n============================================\n";
        std::cout << "Login successful! Welcome, Admin!\n";
        std::cout << "============================================\n";
        console.pause();
        return true;
    }
    std::cout << "\nLogin failed! Incorrect username or password.\n";
    std::cout << "--------------------------------------------\n";
    console.pause();
    return false;
}

// ---------------------------------------------------------------- entry point

void mainMenu(Session& session, Console& console) {
    while (true) {
        console.clear();
        std::cout << "\n\n\t\t\t\t============================================\n";
        std::cout << "\t\t\t\t        Welcome to Online Supermarket System\n";
        std::cout << "\t\t\t\t============================================\n";
        std::cout << "Please select an option:\n";
        std::cout << "1. Admin Login\n";
        std::cout << "2. Customer Login\n";
        std::cout << "3. Register as a New Customer\n";
        std::cout << "4. Exit System\n";
        std::cout << "--------------------------------------------\n";
        int choice = 0;
        if (!console.askInt("Enter your choice (1-4): ", choice)) return;

        switch (choice) {
            case 1:
                if (adminLogin(session, console)) adminMenu(session, console);
                break;
            case 2: customerLogin(session, console); break;
            case 3: registerCustomer(session, console); break;
            case 4:
                if (!console.askYesNo("Are you sure you want to exit? (Y/N): ")) break;
                std::cout << "\n============================================\n";
                std::cout << "Thank you for using the Online Supermarket!\n";
                std::cout << "Saving data and exiting...\n";
                std::cout << "============================================\n";
                persist(session);
                return;
            default:
                std::cout << "Invalid choice! Please select a number from 1 to 4.\n";
                std::cout << "--------------------------------------------\n";
                console.pause();
                break;
        }
    }
}

void printUsage() {
    std::cout << "Online Supermarket System (command line)\n\n";
    std::cout << "Usage: supermarket-cli [options]\n\n";
    std::cout << "  --data-dir <path>       Where store.json lives (default: <program folder>/data)\n";
    std::cout << "  --data-file <path>      Use this exact save file instead of <data-dir>/store.json\n";
    std::cout << "  --import-legacy <path>  Import the old text files from this folder, then save\n";
    std::cout << "  --no-pause              Scripted mode: no screen clearing, no 'press enter'\n";
    std::cout << "  --help                  Show this message\n";
}

fs::path defaultDataDirectory(const char* argv0) {
    std::error_code ignored;
    fs::path executable = fs::absolute(argv0 == nullptr ? "supermarket-cli" : argv0, ignored);
    if (ignored) executable = fs::path(argv0 == nullptr ? "." : argv0);
    fs::path folder = executable.parent_path();
    if (folder.empty()) folder = fs::current_path(ignored);
    return folder / "data";
}

}  // namespace

int main(int argc, char** argv) {
    Session session;
    bool noPause = false;
    fs::path dataDirectory = defaultDataDirectory(argc > 0 ? argv[0] : nullptr);
    fs::path dataFileOverride;
    fs::path legacyDirectory;
    bool importLegacy = false;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        auto nextValue = [&](const char* name) -> std::string {
            if (index + 1 >= argc) {
                std::cerr << "Missing value for " << name << "\n";
                std::exit(2);
            }
            return argv[++index];
        };
        if (argument == "--data-dir") {
            dataDirectory = nextValue("--data-dir");
        } else if (argument == "--data-file") {
            dataFileOverride = nextValue("--data-file");
        } else if (argument == "--import-legacy") {
            legacyDirectory = nextValue("--import-legacy");
            importLegacy = true;
        } else if (argument == "--no-pause" || argument == "--plain") {
            noPause = true;
        } else if (argument == "--help" || argument == "-h") {
            printUsage();
            return 0;
        } else {
            std::cerr << "Unknown option: " << argument << "\n";
            printUsage();
            return 2;
        }
    }

    session.interactive = !noPause;
    session.dataFile = dataFileOverride.empty() ? (dataDirectory / "store.json") : dataFileOverride;
    Console console(session.interactive);

    const supermarket::persistence::LoadOutcome outcome =
        supermarket::persistence::load(session.store, session.dataFile);
    if (!outcome.status.ok()) {
        std::cerr << "ERROR: " << outcome.status.message() << "\n";
        return 1;
    }
    if (outcome.recovered) {
        std::cerr << "WARNING: " << outcome.note << "\n";
    } else if (outcome.fileMissing && session.interactive) {
        std::cout << "(starting with an empty store; data will be saved to " << session.dataFile.string()
                  << ")\n";
    }

    if (importLegacy) {
        supermarket::legacy::ImportReport report;
        const Status status = supermarket::legacy::importDirectory(session.store, legacyDirectory, report);
        if (!status.ok()) {
            std::cerr << "ERROR: " << status.message() << "\n";
            return 1;
        }
        std::cout << "Imported " << report.customersImported << " customers, " << report.productsImported
                  << " products and " << report.ordersImported << " orders from " << legacyDirectory.string()
                  << ".\n";
        for (const std::string& warning : report.warnings) std::cout << "  warning: " << warning << "\n";
        persist(session);
        if (!session.interactive) return session.saveFailed ? 1 : 0;
    }

    mainMenu(session, console);

    // Reached on end of input as well as on a clean exit, so a scripted or
    // interrupted session still writes what it changed.
    persist(session);
    if (session.interactive) {
        std::cout << "Data saved to " << session.dataFile.string() << "\n";
    }
    return session.saveFailed ? 1 : 0;
}
