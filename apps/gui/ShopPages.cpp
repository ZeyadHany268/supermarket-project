#include "ShopPages.h"

#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

#include "Theme.h"

namespace {

QTableWidgetItem* textItem(const QString& text, const QColor& colour = QColor()) {
    auto* item = new QTableWidgetItem(text);
    if (colour.isValid()) item->setForeground(colour);
    return item;
}

QTableWidgetItem* numberItem(const QString& text, const QColor& colour = QColor()) {
    auto* item = new QTableWidgetItem(text);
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

void warn(QWidget* parent, const QString& message) {
    QMessageBox::warning(parent, "Not done", message);
}

}  // namespace

// -------------------------------------------------------------------- ShopPage

ShopPage::ShopPage(AppSession& session, std::function<void()> onChanged,
                   std::function<void()> goToCart, QWidget* parent)
    : Page(parent),
      session_(session),
      onChanged_(std::move(onChanged)),
      goToCart_(std::move(goToCart)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    auto* titles = new QVBoxLayout();
    titles->setSpacing(2);
    titles->addWidget(theme::pageTitle("Shop"));
    titles->addWidget(theme::caption("Pick a product, choose a quantity, add it to the cart."));
    layout->addLayout(titles);

    auto* filters = new QHBoxLayout();
    filters->setSpacing(10);
    category_ = new QComboBox();
    category_->addItem("All categories", QString());
    for (const supermarket::Category& category : supermarket::Store::categories()) {
        category_->addItem(QString::fromStdString(category.displayName),
                           QString::fromStdString(category.slug));
    }
    search_ = new QLineEdit();
    search_->setPlaceholderText("Search by name...");
    search_->setClearButtonEnabled(true);
    search_->setMinimumWidth(200);
    minPrice_ = new QDoubleSpinBox();
    minPrice_->setRange(0.0, 1000000000.0);
    minPrice_->setDecimals(2);
    minPrice_->setPrefix("min ");
    minPrice_->setSpecialValueText("min -");
    maxPrice_ = new QDoubleSpinBox();
    maxPrice_->setRange(0.0, 1000000000.0);
    maxPrice_->setDecimals(2);
    maxPrice_->setPrefix("max ");
    maxPrice_->setSpecialValueText("max -");
    filters->addWidget(category_);
    filters->addWidget(search_);
    filters->addWidget(minPrice_);
    filters->addWidget(maxPrice_);
    filters->addStretch(1);
    layout->addLayout(filters);

    table_ = theme::table({"CODE", "NAME", "CATEGORY", "PRICE", "IN STOCK"});
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    layout->addWidget(tableCard(table_, this), 1);

    auto* actions = new QHBoxLayout();
    actions->setSpacing(10);
    actions->addWidget(new QLabel("Quantity"));
    quantity_ = new QSpinBox();
    quantity_->setRange(1, 1000000);
    quantity_->setValue(1);
    actions->addWidget(quantity_);
    auto* add = theme::primaryButton("Add to cart");
    actions->addWidget(add);
    actions->addStretch(1);
    cartLabel_ = new QLabel();
    cartLabel_->setObjectName("caption");
    cartLabel_->setWordWrap(false);
    actions->addWidget(cartLabel_);
    auto* goToCartButton = theme::ghostButton("Go to cart");
    actions->addWidget(goToCartButton);
    layout->addLayout(actions);

    connect(add, &QPushButton::clicked, this, [this] { addSelectedToCart(); });
    connect(goToCartButton, &QPushButton::clicked, this, [this] { goToCart_(); });
    connect(table_, &QTableWidget::doubleClicked, this, [this] { addSelectedToCart(); });
    connect(search_, &QLineEdit::textChanged, this, [this] { rebuild(); });
    connect(category_, &QComboBox::currentIndexChanged, this, [this] { rebuild(); });
    connect(minPrice_, &QDoubleSpinBox::valueChanged, this, [this] { rebuild(); });
    connect(maxPrice_, &QDoubleSpinBox::valueChanged, this, [this] { rebuild(); });
}

void ShopPage::refresh() {
    rebuild();
    updateCartLabel();
}

void ShopPage::rebuild() {
    const QString slug = category_->currentData().toString();
    const QString needle = search_->text().trimmed().toLower();
    const double minPrice = minPrice_->value();
    const double maxPrice = maxPrice_->value();

    table_->setRowCount(0);
    for (const supermarket::Product& product : session_.store.products()) {
        if (!slug.isEmpty() && QString::fromStdString(product.category) != slug) continue;
        if (!needle.isEmpty() && !QString::fromStdString(product.name).toLower().contains(needle)) {
            continue;
        }
        if (minPrice > 0.0 && product.price < minPrice) continue;
        if (maxPrice > 0.0 && product.price > maxPrice) continue;

        const int row = table_->rowCount();
        table_->insertRow(row);
        table_->setItem(row, 0, numberItem(QString::number(product.code), theme::textMuted()));
        table_->item(row, 0)->setData(Qt::UserRole, product.code);
        table_->setItem(row, 1, textItem(QString::fromStdString(product.name)));
        table_->setItem(row, 2,
                        textItem(QString::fromStdString(
                                     supermarket::Store::categoryDisplayName(product.category)),
                                 theme::textMuted()));
        table_->setItem(row, 3, numberItem(theme::money(product.price)));
        table_->setItem(row, 4,
                        numberItem(product.quantity == 0 ? QString("out of stock")
                                                         : QString::number(product.quantity),
                                   stockColour(product.quantity)));
    }
    theme::fitColumns(table_);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
}

void ShopPage::addSelectedToCart() {
    const int row = table_->currentRow();
    if (row < 0) {
        warn(this, "Pick a product in the list first.");
        return;
    }
    const int code = table_->item(row, 0)->data(Qt::UserRole).toInt();
    const supermarket::Product* product = session_.store.product(code);
    if (product == nullptr) return;

    const int wanted = quantity_->value();
    int alreadyInCart = 0;
    for (const CartLine& line : session_.cart) {
        if (line.productCode == code) alreadyInCart = line.quantity;
    }
    if (product->quantity == 0) {
        warn(this, QString("%1 is out of stock.").arg(QString::fromStdString(product->name)));
        return;
    }
    if (alreadyInCart + wanted > product->quantity) {
        warn(this, QString("Only %1 of %2 left, and %3 are already in your cart.")
                      .arg(product->quantity)
                      .arg(QString::fromStdString(product->name))
                      .arg(alreadyInCart));
        return;
    }
    session_.addToCart(code, wanted);
    updateCartLabel();
    onChanged_();
}

void ShopPage::updateCartLabel() {
    cartLabel_->setText(QString("%1 item(s) - %2 EGP")
                            .arg(session_.cartUnits())
                            .arg(theme::money(session_.cartTotal())));
}

// -------------------------------------------------------------------- CartPage

CartPage::CartPage(AppSession& session, std::function<void()> onChanged,
                   std::function<void()> goToOrders, QWidget* parent)
    : Page(parent),
      session_(session),
      onChanged_(std::move(onChanged)),
      goToOrders_(std::move(goToOrders)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    auto* titles = new QVBoxLayout();
    titles->setSpacing(2);
    titles->addWidget(theme::pageTitle("Cart"));
    summary_ = theme::caption("");
    titles->addWidget(summary_);
    layout->addLayout(titles);

    table_ = theme::table({"PRODUCT", "PRICE", "QUANTITY", "LINE TOTAL"});
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    layout->addWidget(tableCard(table_, this), 1);

    auto* actions = new QHBoxLayout();
    actions->setSpacing(10);
    auto* change = theme::ghostButton("Change quantity");
    auto* remove = theme::dangerButton("Remove line");
    auto* clear = theme::ghostButton("Clear cart");
    actions->addWidget(change);
    actions->addWidget(remove);
    actions->addWidget(clear);
    actions->addStretch(1);
    totalLabel_ = theme::sectionTitle("");
    actions->addWidget(totalLabel_);
    auto* place = theme::primaryButton("Place order");
    actions->addWidget(place);
    layout->addLayout(actions);

    connect(change, &QPushButton::clicked, this, [this] { changeQuantity(); });
    connect(remove, &QPushButton::clicked, this, [this] { removeLine(); });
    connect(clear, &QPushButton::clicked, this, [this] {
        session_.clearCart();
        onChanged_();
        rebuild();
    });
    connect(place, &QPushButton::clicked, this, [this] { placeOrder(); });
}

void CartPage::refresh() { rebuild(); }

void CartPage::rebuild() {
    table_->setRowCount(0);
    for (const CartLine& line : session_.cart) {
        const supermarket::Product* product = session_.store.product(line.productCode);
        if (product == nullptr) continue;
        const int row = table_->rowCount();
        table_->insertRow(row);
        table_->setItem(row, 0, textItem(QString::fromStdString(product->name)));
        table_->item(row, 0)->setData(Qt::UserRole, product->code);
        table_->setItem(row, 1, numberItem(theme::money(product->price)));
        table_->setItem(row, 2, numberItem(QString::number(line.quantity)));
        table_->setItem(row, 3, numberItem(theme::money(product->price * line.quantity)));
    }
    theme::fitColumns(table_);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

    totalLabel_->setText(QString("Total %1 EGP").arg(theme::money(session_.cartTotal())));
    summary_->setText(session_.cart.empty()
                          ? QString("Your cart is empty.")
                          : QString("%1 line(s), %2 unit(s)")
                                .arg(session_.cart.size())
                                .arg(session_.cartUnits()));
}

void CartPage::changeQuantity() {
    const int row = table_->currentRow();
    if (row < 0) {
        warn(this, "Pick a line in the cart first.");
        return;
    }
    const int code = table_->item(row, 0)->data(Qt::UserRole).toInt();
    const supermarket::Product* product = session_.store.product(code);
    if (product == nullptr) return;

    QDialog dialog(this);
    dialog.setWindowTitle("Change quantity");
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(12);
    layout->addWidget(theme::sectionTitle(QString::fromStdString(product->name)));
    layout->addWidget(theme::caption(QString("%1 in stock.").arg(product->quantity)));
    auto* amount = new QSpinBox();
    amount->setRange(1, 1000000);
    for (const CartLine& line : session_.cart) {
        if (line.productCode == code) amount->setValue(line.quantity);
    }
    layout->addWidget(amount);
    auto* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    auto* cancel = theme::ghostButton("Cancel");
    auto* accept = theme::primaryButton("Update");
    buttons->addWidget(cancel);
    buttons->addWidget(accept);
    layout->addLayout(buttons);
    connect(cancel, &QPushButton::clicked, &dialog, [&dialog] { dialog.reject(); });
    connect(accept, &QPushButton::clicked, &dialog, [&dialog] { dialog.accept(); });
    if (dialog.exec() != QDialog::Accepted) return;

    if (amount->value() > product->quantity) {
        warn(this, QString("Only %1 in stock.").arg(product->quantity));
        return;
    }
    for (CartLine& line : session_.cart) {
        if (line.productCode == code) line.quantity = amount->value();
    }
    onChanged_();
    rebuild();
}

void CartPage::removeLine() {
    const int row = table_->currentRow();
    if (row < 0) {
        warn(this, "Pick a line in the cart first.");
        return;
    }
    const int code = table_->item(row, 0)->data(Qt::UserRole).toInt();
    session_.cart.erase(std::remove_if(session_.cart.begin(), session_.cart.end(),
                                       [code](const CartLine& line) {
                                           return line.productCode == code;
                                       }),
                        session_.cart.end());
    onChanged_();
    rebuild();
}

void CartPage::placeOrder() {
    if (session_.cart.empty()) {
        warn(this, "The cart is empty.");
        return;
    }
    std::vector<supermarket::Store::OrderRequest> requests;
    for (const CartLine& line : session_.cart) {
        requests.push_back({line.productCode, line.quantity});
    }
    const supermarket::Result<int> created =
        session_.store.createOrder(session_.currentCustomerId, requests);
    if (!created.ok()) {
        warn(this, QString::fromStdString(created.message()));
        return;
    }
    session_.clearCart();
    onChanged_();
    rebuild();

    const supermarket::Order* order = session_.store.order(created.value());
    if (order != nullptr) {
        QMessageBox box(this);
        box.setWindowTitle("Order placed");
        box.setIcon(QMessageBox::Information);
        box.setText(QString("Order %1 placed for %2 EGP.")
                        .arg(order->id)
                        .arg(theme::money(order->total())));
        box.setInformativeText(QString("%1 line(s), %2 unit(s).")
                                   .arg(order->itemCount())
                                   .arg(order->unitCount()));
        box.exec();
    }
    goToOrders_();
}

// ------------------------------------------------------------------ OrdersPage

OrdersPage::OrdersPage(AppSession& session, std::function<void()> onChanged, QWidget* parent)
    : Page(parent), session_(session), onChanged_(std::move(onChanged)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    auto* titles = new QVBoxLayout();
    titles->setSpacing(2);
    titles->addWidget(theme::pageTitle("My orders"));
    titles->addWidget(theme::caption("Select an order to see its lines."));
    layout->addLayout(titles);

    auto* columns = new QHBoxLayout();
    columns->setSpacing(16);

    orders_ = theme::table({"ORDER", "ITEMS", "UNITS", "TOTAL"});
    orders_->setMinimumWidth(330);
    columns->addWidget(tableCard(orders_, this), 2);

    auto* detail = theme::card(this);
    auto* detailLayout = new QVBoxLayout(detail);
    detailLayout->setContentsMargins(20, 18, 20, 18);
    detailLayout->setSpacing(10);
    detailTitle_ = theme::sectionTitle("Order details");
    detailLayout->addWidget(detailTitle_);
    lines_ = theme::table({"PRODUCT", "PRICE", "QTY", "TOTAL"});
    lines_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    detailLayout->addWidget(lines_, 1);
    detailTotal_ = theme::sectionTitle("");
    detailLayout->addWidget(detailTotal_);

    auto* lineActions = new QHBoxLayout();
    lineActions->setSpacing(8);
    auto* addItem = theme::ghostButton("Add item");
    auto* changeQty = theme::ghostButton("Change quantity");
    auto* removeLine = theme::dangerButton("Remove line");
    lineActions->addWidget(addItem);
    lineActions->addWidget(changeQty);
    lineActions->addWidget(removeLine);
    lineActions->addStretch(1);
    detailLayout->addLayout(lineActions);

    auto* orderActions = new QHBoxLayout();
    orderActions->addStretch(1);
    auto* deleteOrder = theme::dangerButton("Delete this order");
    orderActions->addWidget(deleteOrder);
    detailLayout->addLayout(orderActions);

    columns->addWidget(detail, 3);
    layout->addLayout(columns, 1);

    connect(orders_, &QTableWidget::itemSelectionChanged, this, [this] { showSelectedOrder(); });
    connect(deleteOrder, &QPushButton::clicked, this, [this] { deleteSelectedOrder(); });
    connect(addItem, &QPushButton::clicked, this, [this] { addItemToSelected(); });
    connect(changeQty, &QPushButton::clicked, this, [this] { changeSelectedQuantity(); });
    connect(removeLine, &QPushButton::clicked, this, [this] { removeSelectedLine(); });
}

void OrdersPage::refresh() {
    rebuild();
    showSelectedOrder();
}

void OrdersPage::rebuild() {
    const int keep = selectedOrderId();
    orders_->setRowCount(0);
    for (const supermarket::Order* order :
         session_.store.ordersForCustomer(session_.currentCustomerId)) {
        const int row = orders_->rowCount();
        orders_->insertRow(row);
        orders_->setItem(row, 0, numberItem(QString::number(order->id)));
        orders_->item(row, 0)->setData(Qt::UserRole, order->id);
        orders_->setItem(row, 1, numberItem(QString::number(order->itemCount())));
        orders_->setItem(row, 2, numberItem(QString::number(order->unitCount())));
        orders_->setItem(row, 3, numberItem(theme::money(order->total())));
        if (order->id == keep) orders_->selectRow(row);
    }
    theme::fitColumns(orders_);
    if (orders_->currentRow() < 0 && orders_->rowCount() > 0) orders_->selectRow(0);
}

int OrdersPage::selectedOrderId() const {
    const int row = orders_->currentRow();
    if (row < 0) return -1;
    const QTableWidgetItem* item = orders_->item(row, 0);
    return item == nullptr ? -1 : item->data(Qt::UserRole).toInt();
}

void OrdersPage::showSelectedOrder() {
    const int orderId = selectedOrderId();
    const supermarket::Order* order = orderId < 0 ? nullptr : session_.store.order(orderId);
    lines_->setRowCount(0);
    if (order == nullptr) {
        detailTitle_->setText("Order details");
        detailTotal_->setText(orders_->rowCount() == 0 ? "No orders yet." : "Select an order.");
        return;
    }
    detailTitle_->setText(QString("Order %1").arg(order->id));
    for (const supermarket::OrderLine& line : order->lines) {
        const int row = lines_->rowCount();
        lines_->insertRow(row);
        lines_->setItem(row, 0, textItem(QString::fromStdString(line.productName)));
        lines_->setItem(row, 1, numberItem(theme::money(line.unitPrice)));
        lines_->setItem(row, 2, numberItem(QString::number(line.quantity)));
        lines_->setItem(row, 3, numberItem(theme::money(line.lineTotal())));
    }
    theme::fitColumns(lines_);
    lines_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    detailTotal_->setText(QString("Total %1 EGP").arg(theme::money(order->total())));
}

void OrdersPage::deleteSelectedOrder() {
    const int orderId = selectedOrderId();
    if (orderId < 0) {
        warn(this, "Pick an order first.");
        return;
    }
    QMessageBox box(this);
    box.setWindowTitle("Delete order");
    box.setText(QString("Delete order %1? Its products go back into stock.").arg(orderId));
    box.setIcon(QMessageBox::Question);
    box.setStandardButtons(QMessageBox::Yes | QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Cancel);
    if (box.exec() != QMessageBox::Yes) return;

    const supermarket::Status status =
        session_.store.deleteOrder(orderId, session_.currentCustomerId);
    if (!status.ok()) {
        warn(this, QString::fromStdString(status.message()));
        return;
    }
    onChanged_();
    rebuild();
    showSelectedOrder();
}

void OrdersPage::addItemToSelected() {
    const int orderId = selectedOrderId();
    if (orderId < 0) {
        warn(this, "Pick an order first.");
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("Add an item");
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(12);
    layout->addWidget(theme::sectionTitle("Add an item"));
    auto* product = new QComboBox();
    for (const supermarket::Product& item : session_.store.products()) {
        if (item.quantity <= 0) continue;
        product->addItem(QString("%1 - %2 EGP (%3 in stock)")
                             .arg(QString::fromStdString(item.name))
                             .arg(theme::money(item.price))
                             .arg(item.quantity),
                         item.code);
    }
    layout->addWidget(product);
    auto* amount = new QSpinBox();
    amount->setRange(1, 1000000);
    layout->addWidget(amount);
    auto* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    auto* cancel = theme::ghostButton("Cancel");
    auto* accept = theme::primaryButton("Add");
    buttons->addWidget(cancel);
    buttons->addWidget(accept);
    layout->addLayout(buttons);
    connect(cancel, &QPushButton::clicked, &dialog, [&dialog] { dialog.reject(); });
    connect(accept, &QPushButton::clicked, &dialog, [&dialog] { dialog.accept(); });
    if (product->count() == 0) {
        warn(this, "Nothing is in stock, so no item can be added.");
        return;
    }
    if (dialog.exec() != QDialog::Accepted) return;

    const supermarket::Status status = session_.store.addOrderLine(
        orderId, session_.currentCustomerId, product->currentData().toInt(), amount->value());
    if (!status.ok()) {
        warn(this, QString::fromStdString(status.message()));
        return;
    }
    onChanged_();
    rebuild();
    showSelectedOrder();
}

void OrdersPage::changeSelectedQuantity() {
    const int orderId = selectedOrderId();
    const int lineIndex = lines_->currentRow();
    if (orderId < 0 || lineIndex < 0) {
        warn(this, "Pick an order and one of its lines first.");
        return;
    }
    const supermarket::Order* order = session_.store.order(orderId);
    if (order == nullptr || lineIndex >= order->itemCount()) return;
    const supermarket::OrderLine& line = order->lines[static_cast<std::size_t>(lineIndex)];

    QDialog dialog(this);
    dialog.setWindowTitle("Change quantity");
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(12);
    layout->addWidget(theme::sectionTitle(QString::fromStdString(line.productName)));
    const supermarket::Product* product = session_.store.product(line.productCode);
    const int inStock = product != nullptr ? product->quantity : 0;
    layout->addWidget(theme::caption(QString("%1 in stock, plus the %2 already on this line.")
                                         .arg(inStock)
                                         .arg(line.quantity)));
    auto* amount = new QSpinBox();
    amount->setRange(1, 1000000);
    amount->setValue(line.quantity);
    layout->addWidget(amount);
    auto* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    auto* cancel = theme::ghostButton("Cancel");
    auto* accept = theme::primaryButton("Update");
    buttons->addWidget(cancel);
    buttons->addWidget(accept);
    layout->addLayout(buttons);
    connect(cancel, &QPushButton::clicked, &dialog, [&dialog] { dialog.reject(); });
    connect(accept, &QPushButton::clicked, &dialog, [&dialog] { dialog.accept(); });
    if (dialog.exec() != QDialog::Accepted) return;

    const supermarket::Status status = session_.store.changeOrderLineQuantity(
        orderId, session_.currentCustomerId, static_cast<std::size_t>(lineIndex), amount->value());
    if (!status.ok()) {
        warn(this, QString::fromStdString(status.message()));
        return;
    }
    onChanged_();
    rebuild();
    showSelectedOrder();
}

void OrdersPage::removeSelectedLine() {
    const int orderId = selectedOrderId();
    const int lineIndex = lines_->currentRow();
    if (orderId < 0 || lineIndex < 0) {
        warn(this, "Pick an order and one of its lines first.");
        return;
    }
    const supermarket::Status status = session_.store.removeOrderLine(
        orderId, session_.currentCustomerId, static_cast<std::size_t>(lineIndex));
    if (!status.ok()) {
        warn(this, QString::fromStdString(status.message()));
        return;
    }
    onChanged_();
    rebuild();
    showSelectedOrder();
}

// ----------------------------------------------------------------- ProfilePage

ProfilePage::ProfilePage(AppSession& session, std::function<void()> onChanged, QWidget* parent)
    : Page(parent), session_(session), onChanged_(std::move(onChanged)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    layout->addWidget(theme::pageTitle("My profile"));
    summary_ = theme::caption("");
    layout->addWidget(summary_);

    auto* card = theme::card(this);
    card->setMaximumWidth(560);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(24, 22, 24, 22);
    cardLayout->setSpacing(12);

    heading_ = theme::sectionTitle("");
    cardLayout->addWidget(heading_);

    auto* form = new QFormLayout();
    form->setSpacing(10);
    name_ = new QLineEdit();
    phone_ = new QLineEdit();
    location_ = new QLineEdit();
    form->addRow("Name", name_);
    form->addRow("Phone", phone_);
    form->addRow("Location", location_);
    cardLayout->addLayout(form);

    status_ = theme::caption("");
    cardLayout->addWidget(status_);

    auto* saveButton = theme::primaryButton("Save changes");
    auto* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    buttons->addWidget(saveButton);
    cardLayout->addLayout(buttons);

    layout->addWidget(card);
    layout->addStretch(1);

    connect(saveButton, &QPushButton::clicked, this, [this] { save(); });
}

void ProfilePage::refresh() {
    const supermarket::Customer* person = session_.store.customer(session_.currentCustomerId);
    if (person == nullptr) {
        heading_->setText("Not signed in");
        return;
    }
    heading_->setText(QString("Customer %1").arg(person->id));
    name_->setText(QString::fromStdString(person->name));
    phone_->setText(QString::fromStdString(person->phone));
    location_->setText(QString::fromStdString(person->location));
    const std::vector<const supermarket::Order*> orders =
        session_.store.ordersForCustomer(person->id);
    double spent = 0.0;
    for (const supermarket::Order* order : orders) spent += order->total();
    summary_->setText(QString("%1 order(s), %2 EGP spent so far")
                          .arg(orders.size())
                          .arg(theme::money(spent)));
    status_->clear();
}

void ProfilePage::save() {
    const int id = session_.currentCustomerId;
    supermarket::Status status =
        session_.store.setCustomerName(id, name_->text().trimmed().toStdString());
    if (status.ok()) {
        status = session_.store.setCustomerPhone(id, phone_->text().trimmed().toStdString());
    }
    if (status.ok()) {
        status = session_.store.setCustomerLocation(id, location_->text().trimmed().toStdString());
    }
    if (!status.ok()) {
        status_->setStyleSheet("color:#FFB3C0;");
        status_->setText(QString::fromStdString(status.message()));
        return;
    }
    onChanged_();
    refresh();
    status_->setStyleSheet("color:#4ADE80;");
    status_->setText("Saved.");
}
