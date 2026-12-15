#include "AdminPages.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

#include <algorithm>

#include "Theme.h"

namespace {

QTableWidgetItem* textItem(const QString& text, const QColor& colour = QColor()) {
    auto* item = new QTableWidgetItem(text);
    if (colour.isValid()) item->setForeground(colour);
    return item;
}

QTableWidgetItem* numberItem(double value, const QColor& colour = QColor()) {
    auto* item = new QTableWidgetItem(theme::money(value));
    item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    if (colour.isValid()) item->setForeground(colour);
    return item;
}

QTableWidgetItem* countItem(int value, const QColor& colour = QColor()) {
    auto* item = new QTableWidgetItem(QString::number(value));
    item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    if (colour.isValid()) item->setForeground(colour);
    return item;
}

QColor stockColour(int quantity) {
    if (quantity == 0) return theme::danger();
    if (quantity < 5) return theme::warning();
    return QColor();
}

QFrame* tableCard(QWidget* inner, QWidget* parent) {
    auto* card = theme::card(parent);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->addWidget(inner);
    return card;
}

bool confirm(QWidget* parent, const QString& title, const QString& text) {
    QMessageBox box(parent);
    box.setWindowTitle(title);
    box.setText(text);
    box.setIcon(QMessageBox::Question);
    box.setStandardButtons(QMessageBox::Yes | QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Cancel);
    return box.exec() == QMessageBox::Yes;
}

void warn(QWidget* parent, const QString& message) {
    QMessageBox::warning(parent, "Not done", message);
}

QString metricHtml(const QString& value, const QString& label, const QColor& colour = QColor()) {
    return QString("<div style='font-size:28px;font-weight:700;color:%1;'>%2</div>"
                   "<div style='font-size:11px;letter-spacing:1px;color:#A79BA0;'>%3</div>")
        .arg(colour.isValid() ? colour.name() : QString("#FBF7F8"), value, label.toUpper());
}

QLabel* metricWidget(const QString& value, const QString& label,
                     const QColor& colour = QColor()) {
    auto* widget = new QLabel();
    widget->setTextFormat(Qt::RichText);
    widget->setText(metricHtml(value, label, colour));
    return widget;
}

QFrame* metricCard(QLabel* inner, QWidget* parent) {
    auto* card = theme::card(parent);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->addWidget(inner);
    return card;
}

}  // namespace

// --------------------------------------------------------------- ProductDialog

ProductDialog::ProductDialog(const supermarket::Product* existing, QWidget* parent)
    : QDialog(parent), editing_(existing != nullptr) {
    setWindowTitle(editing_ ? "Edit product" : "Add product");
    setMinimumWidth(430);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(14);
    layout->addWidget(theme::sectionTitle(editing_ ? "Edit product" : "New product"));

    auto* form = new QFormLayout();
    form->setSpacing(10);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    name_ = new QLineEdit();
    name_->setPlaceholderText("e.g. red lentils");
    form->addRow("Name", name_);

    category_ = new QComboBox();
    for (const supermarket::Category& category : supermarket::Store::categories()) {
        category_->addItem(QString::fromStdString(category.displayName),
                           QString::fromStdString(category.slug));
    }
    form->addRow("Category", category_);

    price_ = new QDoubleSpinBox();
    price_->setRange(0.0, 1000000000.0);
    price_->setDecimals(2);
    price_->setSingleStep(1.0);
    price_->setSuffix(" EGP");
    form->addRow("Price", price_);

    quantity_ = new QSpinBox();
    quantity_->setRange(0, 2000000000);
    form->addRow("Quantity", quantity_);

    production_ = new QDateEdit(QDate::currentDate());
    production_->setCalendarPopup(true);
    production_->setDisplayFormat("dd/MM/yyyy");
    form->addRow("Produced", production_);

    expiration_ = new QDateEdit(QDate::currentDate().addYears(1));
    expiration_->setCalendarPopup(true);
    expiration_->setDisplayFormat("dd/MM/yyyy");
    form->addRow("Expires", expiration_);

    layout->addLayout(form);

    if (editing_) {
        name_->setText(QString::fromStdString(existing->name));
        const int index = category_->findData(QString::fromStdString(existing->category));
        if (index >= 0) category_->setCurrentIndex(index);
        // The original program could not move a product between categories
        // either, so the field stays fixed while editing.
        category_->setEnabled(false);
        price_->setValue(existing->price);
        quantity_->setValue(existing->quantity);
        production_->setDate(theme::toQDate(existing->productionDate));
        expiration_->setDate(theme::toQDate(existing->expirationDate));
    }

    auto* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    auto* cancel = theme::ghostButton("Cancel");
    auto* save = theme::primaryButton(editing_ ? "Save changes" : "Add product");
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    layout->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, [this] { reject(); });
    connect(save, &QPushButton::clicked, this, [this] { accept(); });
}

supermarket::ProductInput ProductDialog::input() const {
    supermarket::ProductInput input;
    input.name = name_->text().trimmed().toStdString();
    input.category = category_->currentData().toString().toStdString();
    input.price = price_->value();
    input.quantity = quantity_->value();
    input.productionDate = theme::toStoreDate(production_->date());
    input.expirationDate = theme::toStoreDate(expiration_->date());
    return input;
}

// ---------------------------------------------------------------- ProductsPage

ProductsPage::ProductsPage(AppSession& session, std::function<void()> onChanged, QWidget* parent)
    : Page(parent), session_(session), onChanged_(std::move(onChanged)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    auto* titles = new QVBoxLayout();
    titles->setSpacing(2);
    titles->addWidget(theme::pageTitle("Products"));
    summary_ = theme::caption("");
    titles->addWidget(summary_);
    layout->addLayout(titles);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);
    search_ = new QLineEdit();
    search_->setPlaceholderText("Search products by name...");
    search_->setClearButtonEnabled(true);
    search_->setMinimumWidth(240);
    category_ = new QComboBox();
    category_->addItem("All categories", QString());
    for (const supermarket::Category& category : supermarket::Store::categories()) {
        category_->addItem(QString::fromStdString(category.displayName),
                           QString::fromStdString(category.slug));
    }
    auto* add = theme::primaryButton("Add product");
    toolbar->addWidget(search_);
    toolbar->addWidget(category_);
    toolbar->addStretch(1);
    toolbar->addWidget(add);
    layout->addLayout(toolbar);

    table_ = theme::table({"CODE", "NAME", "CATEGORY", "PRICE", "STOCK", "EXPIRES", "PRODUCED"});
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    layout->addWidget(tableCard(table_, this), 1);

    auto* actions = new QHBoxLayout();
    actions->setSpacing(10);
    auto* edit = theme::ghostButton("Edit");
    auto* restock = theme::ghostButton("Restock");
    auto* remove = theme::dangerButton("Delete");
    actions->addWidget(edit);
    actions->addWidget(restock);
    actions->addWidget(remove);
    actions->addStretch(1);
    actions->addWidget(theme::caption("Amber below 5, red at zero."));
    layout->addLayout(actions);

    connect(add, &QPushButton::clicked, this, [this] { addProduct(); });
    connect(edit, &QPushButton::clicked, this, [this] { editProduct(); });
    connect(restock, &QPushButton::clicked, this, [this] { restockProduct(); });
    connect(remove, &QPushButton::clicked, this, [this] { deleteProduct(); });
    connect(table_, &QTableWidget::doubleClicked, this, [this] { editProduct(); });
    connect(search_, &QLineEdit::textChanged, this, [this] { rebuild(); });
    connect(category_, &QComboBox::currentIndexChanged, this, [this] { rebuild(); });
}

void ProductsPage::refresh() { rebuild(); }

void ProductsPage::rebuild() {
    const QString needle = search_->text().trimmed().toLower();
    const QString slug = category_->currentData().toString();

    table_->setRowCount(0);
    int shown = 0;
    for (const supermarket::Product& product : session_.store.products()) {
        if (!slug.isEmpty() && QString::fromStdString(product.category) != slug) continue;
        if (!needle.isEmpty() && !QString::fromStdString(product.name).toLower().contains(needle)) {
            continue;
        }
        const int row = table_->rowCount();
        table_->insertRow(row);
        table_->setItem(row, 0, countItem(product.code, theme::textMuted()));
        table_->item(row, 0)->setData(Qt::UserRole, product.code);
        table_->setItem(row, 1, textItem(QString::fromStdString(product.name)));
        table_->setItem(row, 2,
                        textItem(QString::fromStdString(
                                     supermarket::Store::categoryDisplayName(product.category)),
                                 theme::textMuted()));
        table_->setItem(row, 3, numberItem(product.price));
        table_->setItem(row, 4, countItem(product.quantity, stockColour(product.quantity)));
        table_->setItem(row, 5,
                        textItem(QString::fromStdString(
                                     supermarket::formatDate(product.expirationDate)),
                                 theme::textMuted()));
        table_->setItem(row, 6,
                        textItem(QString::fromStdString(
                                     supermarket::formatDate(product.productionDate)),
                                 theme::textMuted()));
        ++shown;
    }
    theme::fitColumns(table_);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    summary_->setText(QString("%1 of %2 products shown")
                          .arg(shown)
                          .arg(session_.store.products().size()));
}

const supermarket::Product* ProductsPage::selectedProduct() const {
    const int row = table_->currentRow();
    if (row < 0) return nullptr;
    const QTableWidgetItem* item = table_->item(row, 0);
    if (item == nullptr) return nullptr;
    return session_.store.product(item->data(Qt::UserRole).toInt());
}

void ProductsPage::addProduct() {
    ProductDialog dialog(nullptr, this);
    if (dialog.exec() != QDialog::Accepted) return;
    const supermarket::Result<int> created = session_.store.addProduct(dialog.input());
    if (!created.ok()) {
        warn(this, QString::fromStdString(created.message()));
        return;
    }
    onChanged_();
    rebuild();
    for (int row = 0; row < table_->rowCount(); ++row) {
        if (table_->item(row, 0)->data(Qt::UserRole).toInt() == created.value()) {
            table_->selectRow(row);
            break;
        }
    }
}

void ProductsPage::editProduct() {
    const supermarket::Product* product = selectedProduct();
    if (product == nullptr) {
        warn(this, "Pick a product in the table first.");
        return;
    }
    const int code = product->code;
    ProductDialog dialog(product, this);
    if (dialog.exec() != QDialog::Accepted) return;

    const supermarket::ProductInput input = dialog.input();
    // Field by field, so the store validates each change and the first refusal
    // is the one reported.
    supermarket::Status status = session_.store.setProductName(code, input.name);
    if (status.ok()) status = session_.store.setProductPrice(code, input.price);
    if (status.ok()) status = session_.store.setProductQuantity(code, input.quantity);
    if (status.ok()) status = session_.store.setProductProductionDate(code, input.productionDate);
    if (status.ok()) status = session_.store.setProductExpirationDate(code, input.expirationDate);
    if (!status.ok()) {
        warn(this, QString::fromStdString(status.message()));
        return;
    }
    onChanged_();
    rebuild();
}

void ProductsPage::deleteProduct() {
    const supermarket::Product* product = selectedProduct();
    if (product == nullptr) {
        warn(this, "Pick a product in the table first.");
        return;
    }
    const QString name = QString::fromStdString(product->name);
    const int code = product->code;
    if (!confirm(this, "Delete product",
                 QString("Delete \"%1\"? Past orders keep their own copy of the name and price, "
                         "so order history is not affected.").arg(name))) {
        return;
    }
    const supermarket::Status status = session_.store.removeProduct(code);
    if (!status.ok()) {
        warn(this, QString::fromStdString(status.message()));
        return;
    }
    onChanged_();
    rebuild();
}

void ProductsPage::restockProduct() {
    const supermarket::Product* product = selectedProduct();
    if (product == nullptr) {
        warn(this, "Pick a product in the table first.");
        return;
    }
    const int code = product->code;
    const QString name = QString::fromStdString(product->name);
    const int current = product->quantity;

    QDialog dialog(this);
    dialog.setWindowTitle("Restock product");
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(12);
    layout->addWidget(theme::sectionTitle(QString("Restock \"%1\"").arg(name)));
    layout->addWidget(theme::caption(QString("Currently %1 in stock.").arg(current)));
    auto* amount = new QSpinBox();
    amount->setRange(1, 1000000);
    amount->setValue(10);
    layout->addWidget(amount);
    auto* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    auto* cancel = theme::ghostButton("Cancel");
    auto* accept = theme::primaryButton("Add stock");
    buttons->addWidget(cancel);
    buttons->addWidget(accept);
    layout->addLayout(buttons);
    connect(cancel, &QPushButton::clicked, &dialog, [&dialog] { dialog.reject(); });
    connect(accept, &QPushButton::clicked, &dialog, [&dialog] { dialog.accept(); });
    if (dialog.exec() != QDialog::Accepted) return;

    const supermarket::Status status = session_.store.restockProduct(code, amount->value());
    if (!status.ok()) {
        warn(this, QString::fromStdString(status.message()));
        return;
    }
    onChanged_();
    rebuild();
}

// --------------------------------------------------------------- CustomersPage

CustomersPage::CustomersPage(AppSession& session, std::function<void()> onChanged, QWidget* parent)
    : Page(parent), session_(session), onChanged_(std::move(onChanged)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    layout->addWidget(theme::pageTitle("Customers"));
    summary_ = theme::caption("");
    layout->addWidget(summary_);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);
    search_ = new QLineEdit();
    search_->setPlaceholderText("Search customers by name...");
    search_->setClearButtonEnabled(true);
    search_->setMinimumWidth(240);
    toolbar->addWidget(search_);
    toolbar->addStretch(1);
    auto* viewOrders = theme::ghostButton("View orders");
    auto* remove = theme::dangerButton("Delete customer");
    toolbar->addWidget(viewOrders);
    toolbar->addWidget(remove);
    layout->addLayout(toolbar);

    table_ = theme::table({"ID", "NAME", "PHONE", "LOCATION", "ORDERS", "SPENT"});
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    layout->addWidget(tableCard(table_, this), 1);

    connect(search_, &QLineEdit::textChanged, this, [this] { rebuild(); });
    connect(remove, &QPushButton::clicked, this, [this] { deleteCustomer(); });
    connect(viewOrders, &QPushButton::clicked, this, [this] { showCustomerOrders(); });
    connect(table_, &QTableWidget::doubleClicked, this, [this] { showCustomerOrders(); });
}

void CustomersPage::refresh() { rebuild(); }

void CustomersPage::rebuild() {
    const QString needle = search_->text().trimmed().toLower();
    table_->setRowCount(0);
    for (const supermarket::Customer& person : session_.store.customers()) {
        const QString name = QString::fromStdString(person.name);
        if (!needle.isEmpty() && !name.toLower().contains(needle)) continue;
        const std::vector<const supermarket::Order*> orders =
            session_.store.ordersForCustomer(person.id);
        double spent = 0.0;
        for (const supermarket::Order* order : orders) spent += order->total();

        const int row = table_->rowCount();
        table_->insertRow(row);
        table_->setItem(row, 0, countItem(person.id, theme::textMuted()));
        table_->item(row, 0)->setData(Qt::UserRole, person.id);
        table_->setItem(row, 1, textItem(name));
        table_->setItem(row, 2, textItem(QString::fromStdString(person.phone), theme::textMuted()));
        table_->setItem(row, 3,
                        textItem(QString::fromStdString(person.location), theme::textMuted()));
        table_->setItem(row, 4, countItem(static_cast<int>(orders.size())));
        table_->setItem(row, 5, numberItem(spent));
    }
    theme::fitColumns(table_);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    summary_->setText(QString("%1 registered customer(s)").arg(session_.store.customers().size()));
}

const supermarket::Customer* CustomersPage::selectedCustomer() const {
    const int row = table_->currentRow();
    if (row < 0) return nullptr;
    const QTableWidgetItem* item = table_->item(row, 0);
    if (item == nullptr) return nullptr;
    return session_.store.customer(item->data(Qt::UserRole).toInt());
}

void CustomersPage::deleteCustomer() {
    const supermarket::Customer* person = selectedCustomer();
    if (person == nullptr) {
        warn(this, "Pick a customer in the table first.");
        return;
    }
    const int id = person->id;
    const QString name = QString::fromStdString(person->name);
    if (!confirm(this, "Delete customer",
                 QString("Delete %1 (id %2)? Their past orders stay in the sales report, as they "
                         "did in the original program. The id is never reused.")
                     .arg(name)
                     .arg(id))) {
        return;
    }
    const supermarket::Status status = session_.store.removeCustomer(id);
    if (!status.ok()) {
        warn(this, QString::fromStdString(status.message()));
        return;
    }
    onChanged_();
    rebuild();
}

void CustomersPage::showCustomerOrders() {
    const supermarket::Customer* person = selectedCustomer();
    if (person == nullptr) {
        warn(this, "Pick a customer in the table first.");
        return;
    }
    const std::vector<const supermarket::Order*> orders =
        session_.store.ordersForCustomer(person->id);
    QDialog dialog(this);
    dialog.setWindowTitle("Customer orders");
    dialog.resize(720, 440);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(12);
    layout->addWidget(theme::sectionTitle(QString("%1 - %2 order(s)")
                                              .arg(QString::fromStdString(person->name))
                                              .arg(orders.size())));
    if (orders.empty()) {
        layout->addWidget(theme::caption("This customer has not ordered anything yet."));
    } else {
        auto* table = theme::table({"ORDER", "ITEMS", "UNITS", "TOTAL"});
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        table->setRowCount(static_cast<int>(orders.size()));
        for (std::size_t index = 0; index < orders.size(); ++index) {
            const int row = static_cast<int>(index);
            table->setItem(row, 0, countItem(orders[index]->id));
            table->setItem(row, 1, countItem(orders[index]->itemCount()));
            table->setItem(row, 2, countItem(orders[index]->unitCount()));
            table->setItem(row, 3, numberItem(orders[index]->total()));
        }
        theme::fitColumns(table);
        layout->addWidget(table, 1);
    }
    auto* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    auto* close = theme::ghostButton("Close");
    buttons->addWidget(close);
    layout->addLayout(buttons);
    connect(close, &QPushButton::clicked, &dialog, [&dialog] { dialog.accept(); });
    dialog.exec();
}

// ----------------------------------------------------------- AdminOverviewPage

AdminOverviewPage::AdminOverviewPage(AppSession& session, QWidget* parent)
    : Page(parent), session_(session) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    auto* header = new QVBoxLayout();
    header->setSpacing(2);
    header->addWidget(theme::pageTitle("Overview"));
    header->addWidget(theme::caption("A quick read on stock, customers and money."));
    layout->addLayout(header);

    auto* metrics = new QHBoxLayout();
    metrics->setSpacing(16);
    productsMetric_ = metricWidget("0", "products");
    lowStockMetric_ = metricWidget("0", "low stock");
    customersMetric_ = metricWidget("0", "customers");
    revenueMetric_ = metricWidget("0", "revenue EGP");
    metrics->addWidget(metricCard(productsMetric_, this), 1);
    metrics->addWidget(metricCard(lowStockMetric_, this), 1);
    metrics->addWidget(metricCard(customersMetric_, this), 1);
    metrics->addWidget(metricCard(revenueMetric_, this), 1);
    layout->addLayout(metrics);

    auto* recentCard = theme::card(this);
    auto* recentLayout = new QVBoxLayout(recentCard);
    recentLayout->setContentsMargins(20, 18, 20, 14);
    recentLayout->setSpacing(10);
    recentLayout->addWidget(theme::sectionTitle("Recent orders"));
    recentOrders_ = theme::table({"ORDER", "CUSTOMER", "ITEMS", "UNITS", "TOTAL"});
    recentOrders_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    recentLayout->addWidget(recentOrders_, 1);
    layout->addWidget(recentCard, 1);
}

void AdminOverviewPage::refresh() {
    const supermarket::SalesReport sales = session_.store.salesReport();
    int lowStock = 0;
    for (const supermarket::Product& product : session_.store.products()) {
        if (product.quantity < 5) ++lowStock;
    }
    productsMetric_->setText(
        metricHtml(QString::number(session_.store.products().size()), "products"));
    lowStockMetric_->setText(metricHtml(QString::number(lowStock), "low stock",
                                        lowStock > 0 ? theme::warning() : QColor()));
    customersMetric_->setText(
        metricHtml(QString::number(session_.store.customers().size()), "customers"));
    revenueMetric_->setText(metricHtml(theme::money(sales.revenue), "revenue EGP"));

    recentOrders_->setRowCount(0);
    const std::vector<supermarket::Order>& orders = session_.store.orders();
    int shown = 0;
    for (auto it = orders.rbegin(); it != orders.rend() && shown < 8; ++it, ++shown) {
        const int row = recentOrders_->rowCount();
        recentOrders_->insertRow(row);
        recentOrders_->setItem(row, 0, countItem(it->id, theme::textMuted()));
        const supermarket::Customer* person = session_.store.customer(it->customerId);
        recentOrders_->setItem(row, 1,
                               textItem(person != nullptr
                                            ? QString::fromStdString(person->name)
                                            : QString("customer %1").arg(it->customerId)));
        recentOrders_->setItem(row, 2, countItem(it->itemCount()));
        recentOrders_->setItem(row, 3, countItem(it->unitCount()));
        recentOrders_->setItem(row, 4, numberItem(it->total()));
    }
    theme::fitColumns(recentOrders_);
}

// ------------------------------------------------------------------ ReportsPage

ReportsPage::ReportsPage(AppSession& session, QWidget* parent) : Page(parent), session_(session) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    auto* header = new QVBoxLayout();
    header->setSpacing(2);
    header->addWidget(theme::pageTitle("Reports"));
    header->addWidget(theme::caption("The four reports from the original admin panel."));
    layout->addLayout(header);

    auto* tabs = new QTabWidget();
    layout->addWidget(tabs, 1);

    // --- sales --------------------------------------------------------------
    auto* salesTab = new QWidget();
    auto* salesLayout = new QVBoxLayout(salesTab);
    salesLayout->setContentsMargins(0, 16, 0, 0);
    salesLayout->setSpacing(16);
    auto* salesCards = new QHBoxLayout();
    salesCards->setSpacing(16);
    salesOrders_ = metricWidget("0", "orders");
    salesUnits_ = metricWidget("0", "units sold");
    salesRevenue_ = metricWidget("0", "revenue EGP");
    salesCards->addWidget(metricCard(salesOrders_, this), 1);
    salesCards->addWidget(metricCard(salesUnits_, this), 1);
    salesCards->addWidget(metricCard(salesRevenue_, this), 1);
    salesLayout->addLayout(salesCards);
    salesLayout->addWidget(theme::caption(
        "Revenue counts every order in the system, including orders whose customer was later "
        "deleted, exactly as the original sales report did."));
    salesLayout->addStretch(1);
    tabs->addTab(salesTab, "Sales");

    // --- expiry -------------------------------------------------------------
    auto* expiryTab = new QWidget();
    auto* expiryLayout = new QVBoxLayout(expiryTab);
    expiryLayout->setContentsMargins(0, 16, 0, 0);
    expiryLayout->setSpacing(12);
    auto* expiryControls = new QHBoxLayout();
    expiryControls->setSpacing(10);
    expiryControls->addWidget(new QLabel("Today"));
    today_ = new QDateEdit(QDate::currentDate());
    today_->setCalendarPopup(true);
    today_->setDisplayFormat("dd/MM/yyyy");
    expiryControls->addWidget(today_);
    expiryControls->addStretch(1);
    expirySummary_ = theme::caption("");
    expiryControls->addWidget(expirySummary_);
    expiryLayout->addLayout(expiryControls);
    expiryTable_ = theme::table({"CODE", "NAME", "CATEGORY", "EXPIRES", "DAYS LEFT", "STOCK"});
    expiryTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    expiryLayout->addWidget(tableCard(expiryTable_, this), 1);
    tabs->addTab(expiryTab, "Nearing expiry");

    // --- low stock ----------------------------------------------------------
    auto* lowTab = new QWidget();
    auto* lowLayout = new QVBoxLayout(lowTab);
    lowLayout->setContentsMargins(0, 16, 0, 0);
    lowLayout->setSpacing(12);
    auto* lowControls = new QHBoxLayout();
    lowControls->setSpacing(10);
    lowControls->addWidget(new QLabel("Show products with stock below"));
    threshold_ = new QSpinBox();
    threshold_->setRange(1, 1000000);
    threshold_->setValue(5);
    lowControls->addWidget(threshold_);
    lowControls->addStretch(1);
    lowLayout->addLayout(lowControls);
    lowStockTable_ = theme::table({"CODE", "NAME", "CATEGORY", "STOCK", "PRICE"});
    lowStockTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    lowLayout->addWidget(tableCard(lowStockTable_, this), 1);
    tabs->addTab(lowTab, "Low stock");

    // --- statistics ---------------------------------------------------------
    auto* statsTab = new QWidget();
    auto* statsLayout = new QVBoxLayout(statsTab);
    statsLayout->setContentsMargins(0, 16, 0, 0);
    statsLayout->setSpacing(12);
    statisticsSummary_ = theme::caption("");
    statsLayout->addWidget(statisticsSummary_);
    statisticsTable_ = theme::table({"ID", "CUSTOMER", "ORDERS"});
    statisticsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    statsLayout->addWidget(tableCard(statisticsTable_, this), 1);
    tabs->addTab(statsTab, "Orders by customer");

    connect(today_, &QDateEdit::dateChanged, this, [this] { refreshExpiry(); });
    connect(threshold_, &QSpinBox::valueChanged, this, [this] { refreshLowStock(); });
}

void ReportsPage::refresh() {
    refreshSales();
    refreshExpiry();
    refreshLowStock();
    refreshStatistics();
}

void ReportsPage::refreshSales() {
    const supermarket::SalesReport report = session_.store.salesReport();
    salesOrders_->setText(metricHtml(QString::number(report.orderCount), "orders"));
    salesUnits_->setText(metricHtml(QString::number(report.unitsSold), "units sold"));
    salesRevenue_->setText(metricHtml(theme::money(report.revenue), "revenue EGP"));
}

void ReportsPage::refreshExpiry() {
    const supermarket::Date today = theme::toStoreDate(today_->date());
    const std::vector<const supermarket::Product*> items =
        session_.store.productsNearingExpiry(today, 30);
    expiryTable_->setRowCount(0);
    for (const supermarket::Product* product : items) {
        const int row = expiryTable_->rowCount();
        expiryTable_->insertRow(row);
        expiryTable_->setItem(row, 0, countItem(product->code, theme::textMuted()));
        expiryTable_->setItem(row, 1, textItem(QString::fromStdString(product->name)));
        expiryTable_->setItem(row, 2,
                              textItem(QString::fromStdString(
                                           supermarket::Store::categoryDisplayName(product->category)),
                                       theme::textMuted()));
        expiryTable_->setItem(row, 3,
                              textItem(QString::fromStdString(
                                  supermarket::formatDate(product->expirationDate))));
        const int days = supermarket::daysBetween(product->expirationDate, today);
        expiryTable_->setItem(row, 4, countItem(days, days <= 7 ? theme::danger() : theme::warning()));
        expiryTable_->setItem(row, 5, countItem(product->quantity));
    }
    theme::fitColumns(expiryTable_);
    expiryTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    expirySummary_->setText(items.empty()
                                ? QString("Nothing expires in the next 30 days.")
                                : QString("%1 product(s) expire in the next 30 days")
                                      .arg(items.size()));
}

void ReportsPage::refreshLowStock() {
    const int threshold = threshold_->value();
    const std::vector<const supermarket::Product*> items =
        session_.store.productsBelowStock(threshold);
    lowStockTable_->setRowCount(0);
    lowStockTable_->clearSpans();
    if (items.empty()) {
        lowStockTable_->insertRow(0);
        lowStockTable_->setItem(0, 0,
                                textItem(QString("No products have stock below %1.").arg(threshold),
                                         theme::textMuted()));
        lowStockTable_->setSpan(0, 0, 1, lowStockTable_->columnCount());
        return;
    }
    for (const supermarket::Product* product : items) {
        const int row = lowStockTable_->rowCount();
        lowStockTable_->insertRow(row);
        lowStockTable_->setItem(row, 0, countItem(product->code, theme::textMuted()));
        lowStockTable_->setItem(row, 1, textItem(QString::fromStdString(product->name)));
        lowStockTable_->setItem(row, 2,
                                textItem(QString::fromStdString(
                                             supermarket::Store::categoryDisplayName(product->category)),
                                         theme::textMuted()));
        lowStockTable_->setItem(row, 3, countItem(product->quantity, theme::warning()));
        lowStockTable_->setItem(row, 4, numberItem(product->price));
    }
    theme::fitColumns(lowStockTable_);
    lowStockTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
}

void ReportsPage::refreshStatistics() {
    const supermarket::OrderStatistics statistics = session_.store.orderStatistics();
    statisticsSummary_->setText(
        QString("%1 order(s) across %2 customer(s) with at least one order")
            .arg(statistics.totalOrders)
            .arg(statistics.perCustomer.size()));
    statisticsTable_->setRowCount(0);
    for (const supermarket::CustomerOrderCount& row : statistics.perCustomer) {
        const int index = statisticsTable_->rowCount();
        statisticsTable_->insertRow(index);
        statisticsTable_->setItem(index, 0, countItem(row.customerId, theme::textMuted()));
        statisticsTable_->setItem(index, 1, textItem(QString::fromStdString(row.customerName)));
        statisticsTable_->setItem(index, 2, countItem(row.orderCount));
    }
    theme::fitColumns(statisticsTable_);
    statisticsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
}
