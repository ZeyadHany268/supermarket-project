#include "LoginPage.h"

#include <QGridLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "Theme.h"

namespace {

QLabel* wordmark() {
    auto* label = new QLabel();
    label->setTextFormat(Qt::RichText);
    label->setText(
        "<div style='font-size:11px;letter-spacing:4px;color:#E23A5E;font-weight:700;'>"
        "ONLINE</div>"
        "<div style='font-size:34px;font-weight:800;color:#FBF7F8;letter-spacing:-1px;'>"
        "Supermarket</div>");
    return label;
}

QLabel* fieldLabel(const QString& text) {
    auto* label = new QLabel(text);
    label->setStyleSheet("color:#A79BA0;font-size:11px;letter-spacing:1px;font-weight:600;");
    return label;
}

QPushButton* segmentButton(const QString& text) {
    auto* button = new QPushButton(text);
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setStyleSheet(
        "QPushButton{background:transparent;border:1px solid transparent;border-radius:8px;"
        "padding:8px 18px;color:#A79BA0;font-weight:600;}"
        "QPushButton:checked{background:rgba(255,255,255,0.10);color:#FBF7F8;"
        "border:1px solid rgba(255,255,255,0.12);}");
    return button;
}

}  // namespace

LoginPage::LoginPage(AppSession& session, QWidget* parent) : QWidget(parent), session_(session) {
    build();
}

void LoginPage::build() {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 40, 40, 40);
    outer->addStretch(1);

    auto* row = new QHBoxLayout();
    row->addStretch(1);

    auto* card = theme::card(this);
    card->setFixedWidth(430);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(34, 34, 34, 30);
    layout->setSpacing(14);

    layout->addWidget(wordmark());
    auto* tagline = theme::caption(
        "Products, orders and stock for eight categories. Sign in to continue.");
    layout->addWidget(tagline);

    auto* segments = new QHBoxLayout();
    segments->setSpacing(6);
    customerTab_ = segmentButton("Customer");
    adminTab_ = segmentButton("Admin");
    segments->addWidget(customerTab_);
    segments->addWidget(adminTab_);
    segments->addStretch(1);
    layout->addSpacing(6);
    layout->addLayout(segments);

    forms_ = new QStackedWidget();
    forms_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    // --- customer sign in ---------------------------------------------------
    auto* customerForm = new QWidget();
    auto* customerLayout = new QVBoxLayout(customerForm);
    customerLayout->setContentsMargins(0, 4, 0, 0);
    customerLayout->setSpacing(6);
    customerLayout->addWidget(fieldLabel("CUSTOMER ID"));
    customerId_ = new QLineEdit();
    customerId_->setValidator(new QIntValidator(1, 1000000, customerId_));
    customerId_->setPlaceholderText("The id you got when you registered");
    customerLayout->addWidget(customerId_);
    customerLayout->addSpacing(6);
    customerLayout->addWidget(fieldLabel("NAME"));
    customerName_ = new QLineEdit();
    customerName_->setPlaceholderText("Your name, as registered");
    customerLayout->addWidget(customerName_);
    customerLayout->addSpacing(12);
    auto* customerSignIn = theme::primaryButton("Sign in");
    customerSignIn->setMinimumHeight(42);
    customerLayout->addWidget(customerSignIn);
    auto* registerLink = theme::ghostButton("New here? Create an account");
    registerLink->setStyleSheet(
        "QPushButton{background:transparent;border:none;color:#E23A5E;font-weight:600;"
        "text-align:left;padding:6px 0;}QPushButton:hover{color:#FF7D9A;}");
    customerLayout->addWidget(registerLink);
    customerLayout->addWidget(
        theme::caption("Three attempts, exactly like the original program."));
    forms_->addWidget(customerForm);

    // --- admin sign in ------------------------------------------------------
    auto* adminForm = new QWidget();
    auto* adminLayout = new QVBoxLayout(adminForm);
    adminLayout->setContentsMargins(0, 4, 0, 0);
    adminLayout->setSpacing(6);
    adminLayout->addWidget(fieldLabel("USERNAME"));
    adminUser_ = new QLineEdit();
    adminUser_->setPlaceholderText("admin");
    adminLayout->addWidget(adminUser_);
    adminLayout->addSpacing(6);
    adminLayout->addWidget(fieldLabel("PASSWORD"));
    adminPassword_ = new QLineEdit();
    adminPassword_->setEchoMode(QLineEdit::Password);
    adminPassword_->setPlaceholderText("password");
    adminLayout->addWidget(adminPassword_);
    adminLayout->addSpacing(12);
    auto* adminSignIn = theme::primaryButton("Sign in as admin");
    adminSignIn->setMinimumHeight(42);
    adminLayout->addWidget(adminSignIn);
    adminLayout->addWidget(theme::caption(
        "The default account is admin / 1234. It is a demo credential, not a secret."));
    forms_->addWidget(adminForm);

    // --- registration -------------------------------------------------------
    auto* registerForm = new QWidget();
    auto* registerLayout = new QVBoxLayout(registerForm);
    registerLayout->setContentsMargins(0, 4, 0, 0);
    registerLayout->setSpacing(6);
    registerLayout->addWidget(fieldLabel("NAME"));
    registerName_ = new QLineEdit();
    registerName_->setPlaceholderText("Your name");
    registerLayout->addWidget(registerName_);
    registerLayout->addWidget(fieldLabel("PHONE"));
    registerPhone_ = new QLineEdit();
    registerPhone_->setPlaceholderText("Digits, spaces, + - and brackets");
    registerLayout->addWidget(registerPhone_);
    registerLayout->addWidget(fieldLabel("LOCATION"));
    registerLocation_ = new QLineEdit();
    registerLocation_->setPlaceholderText("Area or address");
    registerLayout->addWidget(registerLocation_);
    registerLayout->addSpacing(12);
    auto* createAccount = theme::primaryButton("Create account");
    createAccount->setMinimumHeight(42);
    registerLayout->addWidget(createAccount);
    auto* backToLogin = theme::ghostButton("I already have an account");
    backToLogin->setStyleSheet(
        "QPushButton{background:transparent;border:none;color:#A79BA0;font-weight:600;"
        "text-align:left;padding:6px 0;}QPushButton:hover{color:#F6F1F2;}");
    registerLayout->addWidget(backToLogin);
    forms_->addWidget(registerForm);

    layout->addWidget(forms_);

    error_ = new QLabel();
    error_->setWordWrap(true);
    error_->setStyleSheet(
        "color:#FFB3C0;background:rgba(251,113,133,0.12);border:1px solid "
        "rgba(251,113,133,0.30);border-radius:8px;padding:8px 10px;font-size:12px;");
    error_->hide();
    layout->addWidget(error_);

    row->addWidget(card);
    row->addStretch(1);
    outer->addLayout(row);
    outer->addStretch(1);

    connect(customerTab_, &QPushButton::clicked, this, [this] { showMode(0); });
    connect(adminTab_, &QPushButton::clicked, this, [this] { showMode(1); });
    connect(registerLink, &QPushButton::clicked, this, [this] { showMode(2); });
    connect(backToLogin, &QPushButton::clicked, this, [this] { showMode(0); });
    connect(customerSignIn, &QPushButton::clicked, this, [this] { attemptCustomerLogin(); });
    connect(adminSignIn, &QPushButton::clicked, this, [this] { attemptAdminLogin(); });
    connect(createAccount, &QPushButton::clicked, this, [this] { attemptRegister(); });
    connect(customerId_, &QLineEdit::returnPressed, this, [this] { attemptCustomerLogin(); });
    connect(customerName_, &QLineEdit::returnPressed, this, [this] { attemptCustomerLogin(); });
    connect(adminPassword_, &QLineEdit::returnPressed, this, [this] { attemptAdminLogin(); });
    connect(registerLocation_, &QLineEdit::returnPressed, this, [this] { attemptRegister(); });

    showMode(0);
}

void LoginPage::showMode(int mode) {
    clearError();
    customerTab_->setChecked(mode != 1);
    adminTab_->setChecked(mode == 1);
    if (mode == 2) {
        customerTab_->setChecked(false);
        adminTab_->setChecked(false);
    }
    forms_->setCurrentIndex(mode == 2 ? 2 : mode);
    if (mode == 0) customerId_->setFocus();
    if (mode == 1) adminUser_->setFocus();
    if (mode == 2) registerName_->setFocus();
}

void LoginPage::reset() {
    attemptsLeft_ = 3;
    customerId_->clear();
    customerName_->clear();
    adminUser_->clear();
    adminPassword_->clear();
    registerName_->clear();
    registerPhone_->clear();
    registerLocation_->clear();
    showMode(0);
}

void LoginPage::showError(const QString& message) {
    error_->setText(message);
    error_->show();
}

void LoginPage::clearError() {
    error_->clear();
    error_->hide();
}

void LoginPage::attemptCustomerLogin() {
    clearError();
    const QString idText = customerId_->text().trimmed();
    if (idText.isEmpty() || customerName_->text().trimmed().isEmpty()) {
        showError("Enter both your customer id and your name.");
        return;
    }
    const int id = idText.toInt();
    const supermarket::Customer* person =
        session_.store.authenticateCustomer(id, customerName_->text().trimmed().toStdString());
    if (person == nullptr) {
        --attemptsLeft_;
        if (attemptsLeft_ <= 0) {
            showError("Maximum login attempts reached. Try again in a moment.");
            attemptsLeft_ = 3;
            return;
        }
        showError(QString("Invalid name or id. Attempts remaining: %1").arg(attemptsLeft_));
        return;
    }
    session_.currentCustomerId = person->id;
    if (onCustomerSignedIn) onCustomerSignedIn();
}

void LoginPage::attemptAdminLogin() {
    clearError();
    if (adminUser_->text().isEmpty() || adminPassword_->text().isEmpty()) {
        showError("Enter the admin username and password.");
        return;
    }
    if (!session_.store.authenticateAdmin(adminUser_->text().toStdString(),
                                          adminPassword_->text().toStdString())) {
        showError("Incorrect username or password.");
        return;
    }
    if (onAdminSignedIn) onAdminSignedIn();
}

void LoginPage::attemptRegister() {
    clearError();
    const supermarket::Result<int> created = session_.store.registerCustomer(
        registerName_->text().trimmed().toStdString(),
        registerPhone_->text().trimmed().toStdString(),
        registerLocation_->text().trimmed().toStdString());
    if (!created.ok()) {
        showError(QString::fromStdString(created.message()));
        return;
    }
    QString saveError;
    if (!session_.save(&saveError)) showError(saveError);
    session_.currentCustomerId = created.value();
    if (onCustomerSignedIn) onCustomerSignedIn();
}

void LoginPage::paintEvent(QPaintEvent* event) {
    QWidget::paintEvent(event);
    // Signature element: a thin accent ring behind the card, drawn rather than
    // laid out so it never interferes with the form.
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QPointF center(width() * 0.5, height() * 0.5);
    QRadialGradient ring(center, width() * 0.42);
    ring.setColorAt(0.55, QColor(226, 58, 94, 0));
    ring.setColorAt(0.80, QColor(226, 58, 94, 34));
    ring.setColorAt(0.93, QColor(226, 58, 94, 0));
    painter.fillRect(rect(), ring);
    painter.setPen(QPen(QColor(226, 58, 94, 60), 1.2));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(center, width() * 0.34, width() * 0.34);
}
