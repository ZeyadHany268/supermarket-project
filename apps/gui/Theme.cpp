#include "Theme.h"

#include <QAbstractItemView>
#include <QHeaderView>
#include <QLinearGradient>
#include <QPainter>
#include <QRadialGradient>
#include <QVBoxLayout>

namespace theme {
namespace {

const QColor kBackground("#0B0A0D");
const QColor kSurface(255, 255, 255, 14);      // rgba over the gradient
const QColor kSurfaceStrong(255, 255, 255, 24);
const QColor kBorder(255, 255, 255, 28);
const QColor kAccent("#E23A5E");
const QColor kAccentSoft(226, 58, 94, 46);
const QColor kText("#F6F1F2");
const QColor kTextMuted("#A79BA0");
const QColor kPositive("#4ADE80");
const QColor kWarning("#FBBF24");
const QColor kDanger("#FB7185");

}  // namespace

QColor background() { return kBackground; }
QColor surface() { return kSurface; }
QColor surfaceStrong() { return kSurfaceStrong; }
QColor border() { return kBorder; }
QColor accent() { return kAccent; }
QColor accentSoft() { return kAccentSoft; }
QColor text() { return kText; }
QColor textMuted() { return kTextMuted; }
QColor positive() { return kPositive; }
QColor warning() { return kWarning; }
QColor danger() { return kDanger; }

QString styleSheet() {
    return QString(R"(
QWidget {
    color: #F6F1F2;
    font-size: 13px;
}
QFrame#card {
    background: rgba(255, 255, 255, 0.05);
    border: 1px solid rgba(255, 255, 255, 0.09);
    border-radius: 16px;
}
QFrame#panel {
    background: rgba(255, 255, 255, 0.04);
    border: 1px solid rgba(255, 255, 255, 0.07);
    border-radius: 20px;
}
QLabel#pageTitle {
    font-size: 26px;
    font-weight: 700;
    color: #FBF7F8;
}
QLabel#sectionTitle {
    font-size: 15px;
    font-weight: 600;
    color: #FBF7F8;
}
QLabel#caption {
    color: #A79BA0;
    font-size: 12px;
}
QLabel#metricValue {
    font-size: 28px;
    font-weight: 700;
    color: #FBF7F8;
}
QLabel#metricLabel {
    color: #A79BA0;
    font-size: 11px;
    letter-spacing: 1px;
    text-transform: uppercase;
}
QPushButton {
    background: rgba(255, 255, 255, 0.07);
    border: 1px solid rgba(255, 255, 255, 0.10);
    border-radius: 10px;
    padding: 9px 18px;
    font-weight: 600;
}
QPushButton:hover {
    background: rgba(255, 255, 255, 0.13);
    border-color: rgba(255, 255, 255, 0.18);
}
QPushButton:pressed {
    background: rgba(255, 255, 255, 0.18);
}
QPushButton:disabled {
    color: rgba(255, 255, 255, 0.30);
    background: rgba(255, 255, 255, 0.03);
    border-color: rgba(255, 255, 255, 0.05);
}
QPushButton#primary {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                stop:0 #F0567A, stop:1 #B3123C);
    border: 1px solid rgba(255, 255, 255, 0.16);
    color: #FFF7F9;
}
QPushButton#primary:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                stop:0 #FF6A8C, stop:1 #C5184A);
}
QPushButton#primary:pressed {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                stop:0 #D84568, stop:1 #8E0E30);
}
QPushButton#danger {
    background: rgba(251, 113, 133, 0.14);
    border: 1px solid rgba(251, 113, 133, 0.35);
    color: #FFC3CD;
}
QPushButton#danger:hover {
    background: rgba(251, 113, 133, 0.24);
}
QPushButton#nav {
    text-align: left;
    padding: 11px 16px;
    border: 1px solid transparent;
    border-radius: 10px;
    background: transparent;
    color: #C9BEC2;
    font-weight: 500;
}
QPushButton#nav:hover {
    background: rgba(255, 255, 255, 0.07);
    color: #F6F1F2;
}
QPushButton#nav:checked {
    background: rgba(226, 58, 94, 0.16);
    border: 1px solid rgba(226, 58, 94, 0.42);
    color: #FFE7EC;
    font-weight: 600;
}
QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit {
    background: rgba(0, 0, 0, 0.30);
    border: 1px solid rgba(255, 255, 255, 0.12);
    border-radius: 10px;
    padding: 8px 12px;
    selection-background-color: #B3123C;
    min-height: 18px;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus {
    border: 1px solid rgba(226, 58, 94, 0.75);
    background: rgba(0, 0, 0, 0.42);
}
QLineEdit::placeholder {
    color: rgba(255, 255, 255, 0.30);
}
QComboBox::drop-down, QDateEdit::drop-down {
    border: none;
    width: 22px;
}
QComboBox QAbstractItemView {
    background: #1A1418;
    border: 1px solid rgba(255, 255, 255, 0.14);
    border-radius: 8px;
    selection-background-color: rgba(226, 58, 94, 0.35);
    padding: 4px;
    outline: none;
}
QSpinBox::up-button, QSpinBox::down-button,
QDoubleSpinBox::up-button, QDoubleSpinBox::down-button,
QDateEdit::up-button, QDateEdit::down-button {
    background: rgba(255, 255, 255, 0.08);
    border: none;
    width: 16px;
}
QTableWidget {
    background: transparent;
    border: none;
    gridline-color: rgba(255, 255, 255, 0.06);
    selection-background-color: rgba(226, 58, 94, 0.22);
    selection-color: #FFFFFF;
    alternate-background-color: rgba(255, 255, 255, 0.025);
}
QTableWidget::item {
    padding: 8px 10px;
    border-bottom: 1px solid rgba(255, 255, 255, 0.05);
}
QHeaderView {
    background: transparent;
    border: none;
}
QHeaderView::section {
    background-color: #16101A;
    color: #A79BA0;
    border: none;
    border-bottom: 1px solid rgba(255, 255, 255, 0.10);
    padding: 8px 10px;
    font-size: 11px;
    font-weight: 600;
    letter-spacing: 1px;
    text-transform: uppercase;
    border-left: none;
    border-top: none;
    border-right: none;
}
QTableCornerButton::section {
    background-color: #16101A;
    border: none;
}
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 4px;
}
QScrollBar::handle:vertical {
    background: rgba(255, 255, 255, 0.16);
    border-radius: 5px;
    min-height: 30px;
}
QScrollBar::handle:vertical:hover {
    background: rgba(255, 255, 255, 0.26);
}
QScrollBar::add-line, QScrollBar::sub-line, QScrollBar::add-page, QScrollBar::sub-page {
    background: none;
    height: 0;
}
QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 4px;
}
QScrollBar::handle:horizontal {
    background: rgba(255, 255, 255, 0.16);
    border-radius: 5px;
    min-width: 30px;
}
QTabWidget::pane {
    border: none;
}
QTabBar::tab {
    background: transparent;
    color: #A79BA0;
    padding: 9px 16px;
    margin-right: 6px;
    border-radius: 9px;
    font-weight: 600;
}
QTabBar::tab:selected {
    background: rgba(255, 255, 255, 0.09);
    color: #FBF7F8;
}
QTabBar::tab:hover:!selected {
    color: #F6F1F2;
}
QToolTip {
    background: #1A1418;
    color: #F6F1F2;
    border: 1px solid rgba(255, 255, 255, 0.14);
    padding: 6px 8px;
}
QMessageBox {
    background: #17111A;
}
QCheckBox::indicator {
    width: 16px;
    height: 16px;
    border-radius: 5px;
    border: 1px solid rgba(255, 255, 255, 0.24);
    background: rgba(0, 0, 0, 0.3);
}
QCheckBox::indicator:checked {
    background: #E23A5E;
    border-color: #E23A5E;
}
)");
}

QFrame* card(QWidget* parent) {
    auto* frame = new QFrame(parent);
    frame->setObjectName("card");
    return frame;
}

QFrame* panel(QWidget* parent) {
    auto* frame = new QFrame(parent);
    frame->setObjectName("panel");
    return frame;
}

QLabel* pageTitle(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("pageTitle");
    return label;
}

QLabel* sectionTitle(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("sectionTitle");
    return label;
}

QLabel* caption(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("caption");
    label->setWordWrap(true);
    return label;
}

QLabel* metric(const QString& value, const QString& label, QWidget* parent) {
    auto* container = new QLabel(parent);
    container->setText(QString("<div style='font-size:28px;font-weight:700;color:#FBF7F8;'>%1</div>"
                               "<div style='font-size:11px;letter-spacing:1px;color:#A79BA0;'>%2</div>")
                           .arg(value, label.toUpper()));
    container->setTextFormat(Qt::RichText);
    return container;
}

QPushButton* primaryButton(const QString& text, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("primary");
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QPushButton* ghostButton(const QString& text, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QPushButton* dangerButton(const QString& text, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("danger");
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QPushButton* navButton(const QString& text, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("nav");
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QTableWidget* table(const QStringList& headers, QWidget* parent) {
    auto* widget = new QTableWidget(parent);
    widget->setColumnCount(headers.size());
    widget->setHorizontalHeaderLabels(headers);
    widget->verticalHeader()->setVisible(false);
    widget->setSelectionBehavior(QAbstractItemView::SelectRows);
    widget->setSelectionMode(QAbstractItemView::SingleSelection);
    widget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    widget->setAlternatingRowColors(true);
    widget->setShowGrid(false);
    widget->horizontalHeader()->setHighlightSections(false);
    // Pages stretch their name column explicitly; letting the last section
    // stretch too fights with fitColumns and can push values out of view.
    widget->horizontalHeader()->setStretchLastSection(false);
    widget->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    widget->verticalHeader()->setDefaultSectionSize(38);
    widget->setFocusPolicy(Qt::NoFocus);
    return widget;
}

QString money(double value) {
    return QString::number(value, 'f', 2);
}

QString quantity(int value) { return QString::number(value); }

supermarket::Date toStoreDate(const QDate& date) {
    supermarket::Date result;
    result.day = date.day();
    result.month = date.month();
    result.year = date.year();
    return result;
}

QDate toQDate(const supermarket::Date& date) {
    if (!supermarket::isValidDate(date)) return QDate::currentDate();
    return QDate(date.year, date.month, date.day);
}

void fitColumns(QTableWidget* widget) {
    widget->resizeColumnsToContents();
    for (int column = 0; column < widget->columnCount(); ++column) {
        const int width = widget->columnWidth(column);
        widget->setColumnWidth(column, qMax(width + 14, 74));
    }
}

GradientPanel::GradientPanel(QWidget* parent) : QWidget(parent) {
    setAutoFillBackground(false);
}

void GradientPanel::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QLinearGradient base(0, 0, width(), height());
    base.setColorAt(0.0, QColor("#0B0A0D"));
    base.setColorAt(0.55, QColor("#140E13"));
    base.setColorAt(1.0, QColor("#1B1017"));
    painter.fillRect(rect(), base);

    // Two soft washes give the surface depth without a flat colour anywhere.
    QRadialGradient glow(QPointF(width() * 0.14, height() * 0.06), width() * 0.55);
    glow.setColorAt(0.0, QColor(226, 58, 94, 74));
    glow.setColorAt(1.0, QColor(226, 58, 94, 0));
    painter.fillRect(rect(), glow);

    QRadialGradient glow2(QPointF(width() * 0.92, height() * 0.96), width() * 0.50);
    glow2.setColorAt(0.0, QColor(120, 40, 160, 56));
    glow2.setColorAt(1.0, QColor(120, 40, 160, 0));
    painter.fillRect(rect(), glow2);
}

}  // namespace theme
