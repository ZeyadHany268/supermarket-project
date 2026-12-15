#pragma once

#include <QMainWindow>
#include <QSize>
#include <QStackedWidget>
#include <QVector>

#include <functional>

#include "AdminPages.h"
#include "LoginPage.h"
#include "Session.h"
#include "ShopPages.h"

class QHBoxLayout;
class QLabel;
class QPushButton;
class QVBoxLayout;

// The shell: sign-in on one side, then a sidebar and the pages for whichever
// role is signed in.
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(AppSession session, QWidget* parent = nullptr);

    // Developer aid: walks the pages, grabbing each one to a PNG. Used for
    // headless review; it does not change any data.
    void captureScreenshots(const QString& directory, QSize size = QSize(1360, 860));

private:
    void buildShell();
    void signInAsAdmin();
    void signInAsCustomer();
    void signOut();
    void showPage(int index);
    void persist();
    void rebuildNavigation();
    void clearPages();
    void addPage(const QString& label, Page* page);
    void note(const QString& message, bool error = false);

    AppSession session_;
    QStackedWidget* root_ = nullptr;
    LoginPage* login_ = nullptr;

    QWidget* shell_ = nullptr;
    QVBoxLayout* navigation_ = nullptr;
    QLabel* roleLabel_ = nullptr;
    QLabel* identity_ = nullptr;
    QStackedWidget* pages_ = nullptr;
    QVector<QPushButton*> navButtons_;
    QVector<Page*> pageList_;
    QWidget* pagesContainer_ = nullptr;

    enum class Role { None, Admin, Customer };
    Role role_ = Role::None;
};
