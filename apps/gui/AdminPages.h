#pragma once

#include <functional>

#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QTableWidget>

#include "Session.h"

// Product editor, shared by "add" and "edit".
class ProductDialog : public QDialog {
public:
    explicit ProductDialog(const supermarket::Product* existing, QWidget* parent = nullptr);
    supermarket::ProductInput input() const;
    bool categoryLocked() const { return editing_; }

private:
    bool editing_ = false;
    QLineEdit* name_ = nullptr;
    QComboBox* category_ = nullptr;
    QDoubleSpinBox* price_ = nullptr;
    QSpinBox* quantity_ = nullptr;
    QDateEdit* production_ = nullptr;
    QDateEdit* expiration_ = nullptr;
};

class ProductsPage : public Page {
public:
    ProductsPage(AppSession& session, std::function<void()> onChanged, QWidget* parent = nullptr);
    void refresh() override;

private:
    void rebuild();
    void addProduct();
    void editProduct();
    void deleteProduct();
    void restockProduct();
    const supermarket::Product* selectedProduct() const;

    AppSession& session_;
    std::function<void()> onChanged_;
    QLineEdit* search_ = nullptr;
    QComboBox* category_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* summary_ = nullptr;
};

class CustomersPage : public Page {
public:
    CustomersPage(AppSession& session, std::function<void()> onChanged, QWidget* parent = nullptr);
    void refresh() override;

private:
    void rebuild();
    void deleteCustomer();
    void showCustomerOrders();
    const supermarket::Customer* selectedCustomer() const;

    AppSession& session_;
    std::function<void()> onChanged_;
    QLineEdit* search_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* summary_ = nullptr;
};

class AdminOverviewPage : public Page {
public:
    AdminOverviewPage(AppSession& session, QWidget* parent = nullptr);
    void refresh() override;

private:
    AppSession& session_;
    QLabel* productsMetric_ = nullptr;
    QLabel* lowStockMetric_ = nullptr;
    QLabel* customersMetric_ = nullptr;
    QLabel* revenueMetric_ = nullptr;
    QTableWidget* recentOrders_ = nullptr;
};

class ReportsPage : public Page {
public:
    ReportsPage(AppSession& session, QWidget* parent = nullptr);
    void refresh() override;

private:
    void refreshSales();
    void refreshExpiry();
    void refreshLowStock();
    void refreshStatistics();

    AppSession& session_;
    QLabel* salesOrders_ = nullptr;
    QLabel* salesUnits_ = nullptr;
    QLabel* salesRevenue_ = nullptr;
    QDateEdit* today_ = nullptr;
    QTableWidget* expiryTable_ = nullptr;
    QLabel* expirySummary_ = nullptr;
    QSpinBox* threshold_ = nullptr;
    QTableWidget* lowStockTable_ = nullptr;
    QTableWidget* statisticsTable_ = nullptr;
    QLabel* statisticsSummary_ = nullptr;
};
