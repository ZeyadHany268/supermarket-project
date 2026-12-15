#pragma once

#include <functional>

#include <QWidget>

#include "Session.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;

// The sign-in screen: a customer form, an admin form, and customer
// registration, switched with a segmented control.
class LoginPage : public QWidget {
public:
    explicit LoginPage(AppSession& session, QWidget* parent = nullptr);

    std::function<void()> onAdminSignedIn;
    std::function<void()> onCustomerSignedIn;

    void reset();

    // Used by the screenshot walk in MainWindow.
    void showModeForScreenshot(int mode) { showMode(mode); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void build();
    void showMode(int mode);  // 0 customer, 1 admin, 2 register
    void attemptCustomerLogin();
    void attemptAdminLogin();
    void attemptRegister();
    void showError(const QString& message);
    void clearError();

    AppSession& session_;

    QStackedWidget* forms_ = nullptr;
    QPushButton* customerTab_ = nullptr;
    QPushButton* adminTab_ = nullptr;

    QLineEdit* customerId_ = nullptr;
    QLineEdit* customerName_ = nullptr;
    QLineEdit* adminUser_ = nullptr;
    QLineEdit* adminPassword_ = nullptr;
    QLineEdit* registerName_ = nullptr;
    QLineEdit* registerPhone_ = nullptr;
    QLineEdit* registerLocation_ = nullptr;
    QLabel* error_ = nullptr;
    int attemptsLeft_ = 3;
};
