#pragma once

#include <functional>

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QTableWidget>

#include "Session.h"

class ShopPage : public Page {
public:
    ShopPage(AppSession& session, std::function<void()> onChanged, std::function<void()> goToCart,
             QWidget* parent = nullptr);
    void refresh() override;

private:
    void rebuild();
    void addSelectedToCart();
    void updateCartLabel();

    AppSession& session_;
    std::function<void()> onChanged_;
    std::function<void()> goToCart_;
    QComboBox* category_ = nullptr;
    QLineEdit* search_ = nullptr;
    QDoubleSpinBox* minPrice_ = nullptr;
    QDoubleSpinBox* maxPrice_ = nullptr;
    QTableWidget* table_ = nullptr;
    QSpinBox* quantity_ = nullptr;
    QLabel* cartLabel_ = nullptr;
};

class CartPage : public Page {
public:
    CartPage(AppSession& session, std::function<void()> onChanged,
             std::function<void()> goToOrders, QWidget* parent = nullptr);
    void refresh() override;

private:
    void rebuild();
    void changeQuantity();
    void removeLine();
    void placeOrder();

    AppSession& session_;
    std::function<void()> onChanged_;
    std::function<void()> goToOrders_;
    QTableWidget* table_ = nullptr;
    QLabel* totalLabel_ = nullptr;
    QLabel* summary_ = nullptr;
};

class OrdersPage : public Page {
public:
    OrdersPage(AppSession& session, std::function<void()> onChanged, QWidget* parent = nullptr);
    void refresh() override;

private:
    void rebuild();
    void showSelectedOrder();
    void deleteSelectedOrder();
    void addItemToSelected();
    void changeSelectedQuantity();
    void removeSelectedLine();
    int selectedOrderId() const;

    AppSession& session_;
    std::function<void()> onChanged_;
    QTableWidget* orders_ = nullptr;
    QTableWidget* lines_ = nullptr;
    QLabel* detailTitle_ = nullptr;
    QLabel* detailTotal_ = nullptr;
};

class ProfilePage : public Page {
public:
    ProfilePage(AppSession& session, std::function<void()> onChanged, QWidget* parent = nullptr);
    void refresh() override;

private:
    void save();
    AppSession& session_;
    std::function<void()> onChanged_;
    QLabel* heading_ = nullptr;
    QLabel* summary_ = nullptr;
    QLineEdit* name_ = nullptr;
    QLineEdit* phone_ = nullptr;
    QLineEdit* location_ = nullptr;
    QLabel* status_ = nullptr;
};
