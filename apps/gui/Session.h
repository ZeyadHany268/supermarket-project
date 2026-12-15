// What the GUI keeps between screens: the store, where it is saved, who is
// signed in, and the cart being built.
#pragma once

#include <filesystem>
#include <utility>
#include <vector>

#include <QWidget>

#include "supermarket/Persistence.hpp"
#include "supermarket/Store.hpp"

struct CartLine {
    int productCode = 0;
    int quantity = 0;
};

struct AppSession {
    supermarket::Store store;
    std::filesystem::path dataFile;
    int currentCustomerId = 0;
    std::vector<CartLine> cart;

    // Writes the store to disk. Returns false and fills `error` when it fails.
    bool save(QString* error = nullptr) {
        const supermarket::Status status = supermarket::persistence::save(store, dataFile);
        if (!status.ok() && error != nullptr) *error = QString::fromStdString(status.message());
        return status.ok();
    }

    void clearCart() { cart.clear(); }

    int cartUnits() const {
        int units = 0;
        for (const CartLine& line : cart) units += line.quantity;
        return units;
    }

    double cartTotal() const {
        double total = 0.0;
        for (const CartLine& line : cart) {
            if (const supermarket::Product* product = store.product(line.productCode)) {
                total += product->price * static_cast<double>(line.quantity);
            }
        }
        return total;
    }

    void addToCart(int productCode, int quantity) {
        for (CartLine& line : cart) {
            if (line.productCode == productCode) {
                line.quantity += quantity;
                return;
            }
        }
        cart.push_back({productCode, quantity});
    }
};

// A screen in the shell. refresh() is called every time the page is shown, so
// a page never shows stale data after another page changes something.
class Page : public QWidget {
public:
    explicit Page(QWidget* parent = nullptr) : QWidget(parent) {}
    virtual void refresh() {}
};
