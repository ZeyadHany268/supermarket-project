#include "MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QFrame>
#include <QLinearGradient>
#include <QPainter>
#include <QTabWidget>
#include <QTableWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>

#include "Theme.h"

namespace {

void clearLayout(QLayout* layout) {
    if (layout == nullptr) return;
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            // Leave the layout before the event loop gets to deleteLater, or
            // the old buttons keep painting over the new ones.
            widget->hide();
            widget->setParent(nullptr);
            widget->deleteLater();
        }
        if (QLayout* child = item->layout()) {
            clearLayout(child);
            delete child;
        }
        delete item;
    }
}

QLabel* brandMark() {
    auto* label = new QLabel();
    label->setTextFormat(Qt::RichText);
    label->setText(
        "<div style='font-size:10px;letter-spacing:3px;color:#E23A5E;font-weight:700;'>ONLINE</div>"
        "<div style='font-size:18px;font-weight:800;color:#FBF7F8;'>Supermarket</div>");
    return label;
}

// The small gradient square that stands in for a logo.
class Mark : public QWidget {
public:
    explicit Mark(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedSize(38, 38);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        QLinearGradient gradient(0, 0, width(), height());
        gradient.setColorAt(0.0, QColor("#F0567A"));
        gradient.setColorAt(1.0, QColor("#B3123C"));
        painter.setBrush(gradient);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(rect(), 11, 11);
        painter.setPen(QPen(QColor("#FFF3F6"), 2.4, Qt::SolidLine, Qt::RoundCap));
        QFont font = painter.font();
        font.setBold(true);
        font.setPointSize(15);
        painter.setFont(font);
        painter.drawText(rect(), Qt::AlignCenter, "S");
    }
};

}  // namespace

MainWindow::MainWindow(AppSession session, QWidget* parent)
    : QMainWindow(parent), session_(std::move(session)) {
    setWindowTitle("Online Supermarket");
    // Small enough for a 1366x768 laptop (about 700 logical pixels of height
    // once the taskbar and title bar are gone) and for 150% scaling on a
    // 1920x1080 screen, which leaves a 1280x720 logical workspace.
    setMinimumSize(980, 600);
    resize(1360, 860);

    auto* background = new theme::GradientPanel(this);
    auto* layout = new QVBoxLayout(background);
    layout->setContentsMargins(0, 0, 0, 0);

    root_ = new QStackedWidget();
    layout->addWidget(root_);
    setCentralWidget(background);

    login_ = new LoginPage(session_, this);
    login_->onAdminSignedIn = [this] { signInAsAdmin(); };
    login_->onCustomerSignedIn = [this] { signInAsCustomer(); };
    root_->addWidget(login_);

    buildShell();
    root_->setCurrentWidget(login_);

    statusBar()->setSizeGripEnabled(false);
    statusBar()->setStyleSheet(
        "QStatusBar{background:#0B0A0D;color:#A79BA0;font-size:12px;border:none;}"
        "QStatusBar::item{border:none;}");
}

void MainWindow::buildShell() {
    shell_ = new QWidget();
    auto* layout = new QHBoxLayout(shell_);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(18);

    // --- sidebar ------------------------------------------------------------
    auto* sidebar = theme::panel(shell_);
    sidebar->setFixedWidth(236);
    auto* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(18, 20, 18, 18);
    sidebarLayout->setSpacing(14);

    auto* brand = new QHBoxLayout();
    brand->setSpacing(10);
    brand->addWidget(new Mark());
    brand->addWidget(brandMark());
    brand->addStretch(1);
    sidebarLayout->addLayout(brand);

    roleLabel_ = theme::caption("");
    roleLabel_->setStyleSheet(
        "color:#A79BA0;font-size:10px;letter-spacing:2px;font-weight:700;");
    sidebarLayout->addWidget(roleLabel_);

    navigation_ = new QVBoxLayout();
    navigation_->setSpacing(6);
    sidebarLayout->addLayout(navigation_);
    sidebarLayout->addStretch(1);

    identity_ = theme::caption("");
    sidebarLayout->addWidget(identity_);

    auto* signOutButton = theme::ghostButton("Sign out");
    sidebarLayout->addWidget(signOutButton);
    connect(signOutButton, &QPushButton::clicked, this, [this] { signOut(); });

    layout->addWidget(sidebar);

    // --- pages --------------------------------------------------------------
    pagesContainer_ = new QWidget(shell_);
    auto* pagesLayout = new QVBoxLayout(pagesContainer_);
    pagesLayout->setContentsMargins(4, 4, 4, 4);
    pages_ = new QStackedWidget();
    pagesLayout->addWidget(pages_);
    layout->addWidget(pagesContainer_, 1);

    root_->addWidget(shell_);
}

void MainWindow::clearPages() {
    while (pages_->count() > 0) {
        QWidget* widget = pages_->widget(0);
        pages_->removeWidget(widget);
        widget->deleteLater();
    }
    pageList_.clear();
    navButtons_.clear();
    clearLayout(navigation_);
}

void MainWindow::addPage(const QString& label, Page* page) {
    const int index = pages_->addWidget(page);
    pageList_.push_back(page);
    auto* button = theme::navButton(label);
    navigation_->addWidget(button);
    navButtons_.push_back(button);
    connect(button, &QPushButton::clicked, this, [this, index] { showPage(index); });
    if (index == 0) button->setChecked(true);
}

void MainWindow::showPage(int index) {
    if (index < 0 || index >= pageList_.size()) return;
    pages_->setCurrentIndex(index);
    for (int i = 0; i < navButtons_.size(); ++i) navButtons_[i]->setChecked(i == index);
    pageList_[index]->refresh();
}

void MainWindow::signInAsAdmin() {
    role_ = Role::Admin;
    clearPages();
    roleLabel_->setText("ADMIN CONSOLE");
    identity_->setText("Signed in as admin");

    addPage("Overview", new AdminOverviewPage(session_, this));
    addPage("Products",
            new ProductsPage(session_, [this] { persist(); }, this));
    addPage("Customers",
            new CustomersPage(session_, [this] { persist(); }, this));
    addPage("Reports", new ReportsPage(session_, this));

    root_->setCurrentWidget(shell_);
    showPage(0);
}

void MainWindow::signInAsCustomer() {
    role_ = Role::Customer;
    clearPages();
    roleLabel_->setText("CUSTOMER");
    const supermarket::Customer* person = session_.store.customer(session_.currentCustomerId);
    identity_->setText(person != nullptr
                           ? QString("Signed in as %1 (id %2)")
                                 .arg(QString::fromStdString(person->name))
                                 .arg(person->id)
                           : QString("Signed in"));

    addPage("Shop", new ShopPage(session_, [this] { persist(); },
                                 [this] {
                                     for (int i = 0; i < navButtons_.size(); ++i) {
                                         if (navButtons_[i]->text() == "Cart") showPage(i);
                                     }
                                 },
                                 this));
    addPage("Cart", new CartPage(session_, [this] { persist(); },
                                 [this] {
                                     for (int i = 0; i < navButtons_.size(); ++i) {
                                         if (navButtons_[i]->text() == "My orders") showPage(i);
                                     }
                                 },
                                 this));
    addPage("My orders", new OrdersPage(session_, [this] { persist(); }, this));
    addPage("My profile", new ProfilePage(session_, [this] { persist(); }, this));

    root_->setCurrentWidget(shell_);
    showPage(0);
}

void MainWindow::signOut() {
    session_.clearCart();
    session_.currentCustomerId = 0;
    role_ = Role::None;
    clearPages();
    login_->reset();
    root_->setCurrentWidget(login_);
}

void MainWindow::persist() {
    QString error;
    if (!session_.save(&error)) {
        note(QString("Could not save: %1").arg(error), true);
        return;
    }
    note("Saved");
}

void MainWindow::note(const QString& message, bool error) {
    statusBar()->setStyleSheet(
        error ? "QStatusBar{background:#0B0A0D;color:#FFB3C0;font-size:12px;border:none;}"
                "QStatusBar::item{border:none;}"
              : "QStatusBar{background:#0B0A0D;color:#A79BA0;font-size:12px;border:none;}"
                "QStatusBar::item{border:none;}");
    statusBar()->showMessage(message, error ? 8000 : 2200);
}

void MainWindow::captureScreenshots(const QString& directory, QSize size) {
    resize(size);
    QDir().mkpath(directory);
    auto save = [this, &directory](const QString& name) {
        QApplication::processEvents();
        QApplication::processEvents();
        grab().save(directory + "/" + name);
    };

    root_->setCurrentWidget(login_);
    login_->reset();
    save("01-login.png");

    login_->showModeForScreenshot(1);
    save("02-login-admin.png");
    login_->showModeForScreenshot(2);
    save("03-login-register.png");
    login_->reset();

    signInAsAdmin();
    const QStringList adminPages{"04-admin-overview.png", "05-admin-products.png",
                                 "06-admin-customers.png", "07-admin-reports.png"};
    for (int index = 0; index < adminPages.size() && index < pageList_.size(); ++index) {
        showPage(index);
        save(adminPages[index]);
    }
    // The reports page has tabs; capture the expiry tab too.
    showPage(3);
    QApplication::processEvents();
    if (auto* tabs = pageList_[3]->findChild<QTabWidget*>()) {
        tabs->setCurrentIndex(1);
        save("08-admin-reports-expiry.png");
        tabs->setCurrentIndex(2);
        save("09-admin-reports-lowstock.png");
        tabs->setCurrentIndex(0);
    }

    signOut();
    if (!session_.store.customers().empty()) {
        session_.currentCustomerId = session_.store.customers().front().id;
        signInAsCustomer();
        const QStringList customerPages{"10-shop.png", "11-cart.png", "12-my-orders.png",
                                        "13-my-profile.png"};
        for (int index = 0; index < customerPages.size() && index < pageList_.size(); ++index) {
            if (index == 1) {
                // Put something in the cart so the page has content.
                if (session_.cart.empty() && !session_.store.products().empty()) {
                    session_.addToCart(session_.store.products().front().code, 2);
                }
            }
            showPage(index);
            save(customerPages[index]);
        }
        showPage(2);
        QApplication::processEvents();
        if (!pageList_[2]->findChildren<QTableWidget*>().isEmpty()) {
            auto* orders = pageList_[2]->findChildren<QTableWidget*>().first();
            if (orders->rowCount() > 0) orders->selectRow(0);
        }
        save("14-my-orders-selected.png");
        session_.clearCart();
    }
    signOut();
}
