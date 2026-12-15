// Look and feel for the desktop app: one palette, one stylesheet, and the few
// widget factories the pages share, so every screen is built the same way.
#pragma once

#include <QColor>
#include <QDate>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTableWidget>
#include <QWidget>

#include "supermarket/Date.hpp"

namespace theme {

// Palette: near-black with a rose undertone, one accent, calm secondary text.
QColor background();
QColor surface();
QColor surfaceStrong();
QColor border();
QColor accent();
QColor accentSoft();
QColor text();
QColor textMuted();
QColor positive();
QColor warning();
QColor danger();

// The whole stylesheet, applied once to the application.
QString styleSheet();

// Widget factories ---------------------------------------------------------
QFrame* card(QWidget* parent = nullptr);
QFrame* panel(QWidget* parent = nullptr);  // heavier card, for the sidebar
QLabel* pageTitle(const QString& text, QWidget* parent = nullptr);
QLabel* sectionTitle(const QString& text, QWidget* parent = nullptr);
QLabel* caption(const QString& text, QWidget* parent = nullptr);
QLabel* metric(const QString& value, const QString& label, QWidget* parent = nullptr);
QPushButton* primaryButton(const QString& text, QWidget* parent = nullptr);
QPushButton* ghostButton(const QString& text, QWidget* parent = nullptr);
QPushButton* dangerButton(const QString& text, QWidget* parent = nullptr);
QPushButton* navButton(const QString& text, QWidget* parent = nullptr);
QTableWidget* table(const QStringList& headers, QWidget* parent = nullptr);

// Convenience --------------------------------------------------------------
QString money(double value);
QString quantity(int value);
supermarket::Date toStoreDate(const QDate& date);
QDate toQDate(const supermarket::Date& date);
void fitColumns(QTableWidget* table);

// A widget that paints the app background: a diagonal gradient with two soft
// colour washes. This is the app's signature surface.
class GradientPanel : public QWidget {
public:
    explicit GradientPanel(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

}  // namespace theme
