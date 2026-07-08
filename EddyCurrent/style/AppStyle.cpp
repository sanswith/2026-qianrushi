// AppStyle.cpp
#include "AppStyle.h"

#include "ElaTheme.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>

namespace {
QString colorCss(const QColor &color)
{
    return color.name(QColor::HexArgb);
}

AppTheme::Mode toAppThemeMode(ElaThemeType::ThemeMode mode)
{
    return mode == ElaThemeType::Dark ? AppTheme::Dark : AppTheme::Light;
}
}

AppTheme::Mode AppStyle::currentThemeMode()
{
    return toAppThemeMode(eTheme->getThemeMode());
}

bool AppStyle::isDarkTheme()
{
    return currentThemeMode() == AppTheme::Dark;
}

AppTheme::Palette AppStyle::palette(AppTheme::Mode mode)
{
    if (mode == AppTheme::Dark) {
        return {
            QColor("#111827"), QColor("#1f2937"), QColor("#0f172a"), QColor("#111827"),
            QColor("#1f2937"), QColor("#334155"), QColor("#f8fafc"), QColor("#cbd5e1"),
            QColor("#94a3b8"), QColor("#22c55e"), QColor("#16a34a"), QColor("#15803d"),
            QColor("#123524"), QColor("#86efac"), QColor("#ef4444"), QColor("#dc2626"),
            QColor("#b91c1c"), QColor("#0f172a"), QColor("#334155"), QColor("#475569"),
            QColor("#22c55e"), QColor("#052e16"), QColor("#334155"), QColor("#0f172a"),
            QColor("#1e293b"), QColor(148,163,184,65), QColor(148,163,184,150), QColor(203,213,225,190),
            QColor("#334155"), QColor("#64748b"), QColor("#cbd5e1"), QColor("#0b1220"),
            QColor("#1e293b"), QColor("#0f172a"), QColor("#475569")
        };
    }

    return {
        QColor("#f3f4f6"), QColor("#f5f5f5"), QColor("#ffffff"), QColor("#f7f9fc"),
        QColor("#f8f8f8"), QColor("#efefef"), QColor("#111827"), QColor("#6b7280"),
        QColor("#9ca3af"), QColor("#22c55e"), QColor("#16a34a"), QColor("#15803d"),
        QColor("#dcfce7"), QColor("#15803d"), QColor("#ef4444"), QColor("#dc2626"),
        QColor("#991b1b"), QColor("#ffffff"), QColor("#e5e7eb"), QColor("#d1d5db"),
        QColor("#22c55e"), QColor("#f0fdf4"), QColor("#e5e7eb"), QColor("#f9fafb"),
        QColor("#f3f4f6"), QColor(148,163,184,55), QColor(100,116,139,140), QColor(71,85,105,185),
        QColor("#e9eff7"), QColor("#cdd7e6"), QColor("#64748b"), QColor("#fbfdff"),
        QColor("#e2eaf4"), QColor("#f7f9fc"), QColor("#c6d2e2")
    };
}

// ---------------------------------------------------------------------------
// Surface / container styles
// ---------------------------------------------------------------------------

QString AppStyle::displaySurface(bool topCard)
{
    const auto p = palette();
    return topCard
        ? QStringLiteral(
            "QFrame{"
            "background:%1;"
            "border:1px solid %2;"
            "border-top-left-radius:12px;"
            "border-top-right-radius:12px;"
            "border-bottom-left-radius:0px;"
            "border-bottom-right-radius:0px;"
            "}"
          ).arg(colorCss(p.surfaceBg), colorCss(p.chartPlotBorder))
        : QStringLiteral(
            "QFrame{"
            "background:%1;"
            "border:1px solid %2;"
            "border-top-left-radius:0px;"
            "border-top-right-radius:0px;"
            "border-bottom-left-radius:12px;"
            "border-bottom-right-radius:12px;"
            "}"
          ).arg(colorCss(p.surfaceBg), colorCss(p.chartPlotBorder));
}

QString AppStyle::card()
{
    const auto p = palette();
    return QStringLiteral(
        "QFrame[card='true']{background:%1; border:1px solid %2; border-radius:12px;}"
        "QLabel{background:transparent;}"
    ).arg(colorCss(p.cardBg), colorCss(p.cardBorder));
}

QString AppStyle::navPanel()
{
    const auto p = palette();
    return QStringLiteral(
        "QFrame{"
        "background:%1;"
        "border:none;"
        "border-top-left-radius:16px;"
        "border-bottom-left-radius:16px;"
        "border-top-right-radius:0px;"
        "border-bottom-right-radius:0px;"
        "}"
    ).arg(colorCss(p.panelBg));
}

QString AppStyle::paramPanel()
{
    const auto p = palette();
    return QStringLiteral(
        "QFrame{"
        "background:%1;"
        "border:none;"
        "border-top-left-radius:0px;"
        "border-bottom-left-radius:0px;"
        "border-top-right-radius:0px;"
        "border-bottom-right-radius:0px;"
        "}"
    ).arg(colorCss(p.panelBg));
}

QString AppStyle::displayCard()
{
    const auto p = palette();
    return QStringLiteral(
        "QFrame{"
        "background:%1;"
        "border:none;"
        "border-top-right-radius:16px;"
        "border-bottom-right-radius:16px;"
        "border-top-left-radius:0px;"
        "border-bottom-left-radius:0px;"
        "}"
    ).arg(colorCss(p.displayCardBg));
}

QString AppStyle::transparentFrame()
{
    return QStringLiteral("QFrame{background:transparent; border:none;}");
}

QString AppStyle::scrollArea()
{
    return QStringLiteral("QScrollArea{background:transparent; border:none;} QWidget{background:transparent;}");
}

QString AppStyle::statusCard()
{
    const auto p = palette();
    return QStringLiteral("QFrame{background:%1; border:1px solid %2; border-radius:12px;}")
        .arg(colorCss(p.statusBg), colorCss(p.statusBorder));
}

QString AppStyle::statusText()
{
    const auto p = palette();
    return QStringLiteral("color:%1; font-size:13px; background:transparent; border:none; padding:2px 0;")
        .arg(colorCss(p.textSecondary));
}

QString AppStyle::noticeText(bool isError)
{
    const auto p = palette();
    return QStringLiteral("QLabel{color:%1; font-size:13px; padding:6px 0;}")
        .arg(colorCss(isError ? p.danger : p.successText));
}

QString AppStyle::settingsInputRow()
{
    const auto p = palette();
    return QStringLiteral(
        "QWidget{background:%1; border:1px solid %2; border-radius:12px;}"
        "QLabel{background:transparent; border:none; color:%3;}"
    ).arg(colorCss(p.inputBg), colorCss(p.inputBorder), colorCss(p.textPrimary));
}

QString AppStyle::optionCard()
{
    const auto p = palette();
    return QStringLiteral(
        "QWidget{background:%1; border:1px solid %2; border-radius:12px;}"
        "QLabel{background:transparent; border:none; color:%3;}"
    ).arg(colorCss(p.cardBg), colorCss(p.cardBorder), colorCss(p.textPrimary));
}

QString AppStyle::insetCard()
{
    const auto p = palette();
    return QStringLiteral(
        "QWidget{background:%1; border:1px solid %2; border-radius:10px;}"
        "QLabel{background:transparent; border:none; color:%3;}"
    ).arg(colorCss(p.surfaceBg), colorCss(p.cardBorder), colorCss(p.textPrimary));
}

QString AppStyle::historyScrollBar()
{
    const auto p = palette();
    return QStringLiteral(
        "QScrollBar:horizontal{background:transparent; height:14px; margin:0px; border:none;}"
        "QScrollBar::groove:horizontal{background:%1; height:6px; border-radius:3px;}"
        "QScrollBar::handle:horizontal{background:%2; min-width:36px; border-radius:3px;}"
        "QScrollBar::handle:horizontal:hover{background:%3;}"
        "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px; height:0px; border:none; background:transparent;}"
        "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:transparent;}"
    ).arg(colorCss(p.scrollGroove), colorCss(p.scrollHandle), colorCss(p.scrollHandleHover));
}

QString AppStyle::splitterHandle(Qt::Orientation orientation, int thickness)
{
    const QString dim = orientation == Qt::Horizontal
        ? QStringLiteral("width:%1px;").arg(thickness)
        : QStringLiteral("height:%1px;").arg(thickness);
    return QStringLiteral("QSplitter::handle{background:transparent; %1}QSplitter::handle:hover{background:transparent;}")
        .arg(dim);
}

// ---------------------------------------------------------------------------
// Text label styles
// ---------------------------------------------------------------------------

QString AppStyle::pageTitle()
{
    const auto p = palette();
    return QStringLiteral(
        "font-size:22px; font-weight:700; color:%1;"
        "background:transparent; border:none; padding:0; margin:0;"
    ).arg(colorCss(p.textPrimary));
}

QString AppStyle::sectionTitle()
{
    const auto p = palette();
    return QStringLiteral(
        "font-size:17px; font-weight:700; color:%1;"
        "background:transparent; border:none;"
    ).arg(colorCss(p.textPrimary));
}

QString AppStyle::sectionHint()
{
    const auto p = palette();
    return QStringLiteral(
        "color:%1; font-size:12px; line-height:1.4;"
        "background:transparent;"
    ).arg(colorCss(p.textSecondary));
}

QString AppStyle::formLabel(bool prominent)
{
    const auto p = palette();
    return QStringLiteral(
        "color:%1; font-size:13px; font-weight:600;"
        "background:transparent; border:none;"
    ).arg(colorCss(prominent ? p.textPrimary : p.textSecondary));
}

QString AppStyle::mutedHintText()
{
    const auto p = palette();
    return QStringLiteral(
        "color:%1; font-size:13px; font-style:italic; padding:8px 4px;"
        "background:transparent; border:none;"
    ).arg(colorCss(p.textMuted));
}

QString AppStyle::panelHeaderTitle()
{
    const auto p = palette();
    return QStringLiteral(
        "font-size:13px; font-weight:700; color:%1;"
        "background:transparent; border:none;"
    ).arg(colorCss(p.textPrimary));
}

QString AppStyle::panelHeaderMeta()
{
    const auto p = palette();
    return QStringLiteral(
        "font-size:12px; color:%1;"
        "background:transparent; border:none;"
    ).arg(colorCss(p.textMuted));
}

QString AppStyle::displayHeaderBadge()
{
    const auto p = palette();
    return QStringLiteral(
        "QLabel{"
        "background:%1; color:%2; border:none;"
        "border-radius:10px; padding:6px 10px;"
        "font-size:12px; font-weight:700;"
        "}"
    ).arg(colorCss(p.accentSoft), colorCss(p.successText));
}

// ---------------------------------------------------------------------------
// Input widget styles
// ---------------------------------------------------------------------------

QString AppStyle::inputField()
{
    const auto p = palette();
    return QStringLiteral(
        "QComboBox,QLineEdit{"
        "background:%1;"
        "border:1px solid %2;"
        "border-radius:10px;"
        "padding:9px 10px;"
        "color:%3;"
        "selection-background-color:#bbf7d0;"
        "}"
        "QComboBox:hover,QLineEdit:hover{border:1px solid %4;}"
        "QComboBox:focus,QLineEdit:focus{border:1px solid %5; background:%6;}"
        "QComboBox::drop-down{border:none; width:24px; background:transparent;}"
        "QComboBox::down-arrow{image:none; border:none;}"
        "QComboBox QAbstractItemView{"
        "background:%1;"
        "color:%3;"
        "border:1px solid %2;"
        "selection-background-color:%7;"
        "selection-color:%8;"
        "outline:none;"
        "}"
        "QComboBox QAbstractItemView::item{"
        "background:transparent;"
        "color:%3;"
        "min-height:28px;"
        "padding:6px 10px;"
        "}"
        "QComboBox QAbstractItemView::item:selected{"
        "background:%7;"
        "color:%8;"
        "}"
        "QComboBox QAbstractItemView::item:hover{"
        "background:%6;"
        "color:%3;"
        "}"
    ).arg(colorCss(p.inputBg), colorCss(p.inputBorder), colorCss(p.textPrimary),
           colorCss(p.inputHoverBorder), colorCss(p.inputFocusBorder), colorCss(p.inputFocusBg),
           colorCss(p.accentSoft), colorCss(p.textPrimary));
}

QString AppStyle::searchBox()
{
    const auto p = palette();
    return QStringLiteral(
        "QLineEdit{background:%1; border:none; border-radius:14px; padding:10px 14px; color:%2;}"
        "QLineEdit:focus{background:%3; border:1px solid %4;}"
    ).arg(colorCss(p.statusBg), colorCss(p.textPrimary), colorCss(p.inputFocusBg), colorCss(p.accent));
}

QString AppStyle::channelCheckBox(const QColor &accentColor)
{
    const auto p = palette();
    return QStringLiteral(
        "QCheckBox{color:%1; font-size:13px; font-weight:700; padding:2px 0px; background:transparent;}"
        "QCheckBox::indicator{width:14px; height:14px; border-radius:7px; border:1px solid %2; background:%3;}"
        "QCheckBox::indicator:checked{background:%4; border:1px solid %4;}"
    ).arg(colorCss(p.textPrimary), colorCss(p.inputBorder), colorCss(p.inputBg), colorCss(accentColor));
}

// ---------------------------------------------------------------------------
// Button styles
// ---------------------------------------------------------------------------

QString AppStyle::navButton()
{
    const auto p = palette();
    return QStringLiteral(
        "QToolButton{"
        "background:transparent;"
        "border:none;"
        "border-radius:16px;"
        "min-width:64px; min-height:64px; max-width:64px; max-height:64px;"
        "padding:0px;"
        "text-align:center;"
        "color:%1;"
        "font-size:26px;"
        "font-weight:700;"
        "}"
        "QToolButton:hover{background:%2; color:%3;}"
        "QToolButton:checked{background:%4; color:%5; border:none;}"
        "QToolButton:pressed{background:%6;}"
    ).arg(colorCss(p.textSecondary), colorCss(p.statusBg), colorCss(p.textPrimary),
           colorCss(p.accentSoft), colorCss(p.successText), colorCss(p.inputBorder));
}

QString AppStyle::brandButton()
{
    const auto p = palette();
    return QStringLiteral(
        "QToolButton{font-size:24px; font-weight:800; color:#ffffff;"
        "background:%1; border:none; border-radius:16px;}"
        "QToolButton:hover{background:%2;}"
        "QToolButton:pressed{background:%3;}"
    ).arg(colorCss(p.accent), colorCss(p.accentHover), colorCss(p.accentPressed));
}

QString AppStyle::navAcquireButton(bool running)
{
    const auto p = palette();
    if (running) {
        return QStringLiteral(
            "QToolButton{background:%1; border:none; border-radius:16px;"
            "min-width:64px; min-height:64px; max-width:64px; max-height:64px;"
            "padding:0px; text-align:center; color:#ffffff; font-size:38px; font-weight:800;}"
            "QToolButton:hover{background:%2; color:#ffffff;}"
            "QToolButton:pressed{background:%3;}"
            "QToolButton:checked{background:%1; color:#ffffff; border:none;}"
        ).arg(colorCss(p.danger), colorCss(p.dangerHover), colorCss(p.dangerPressed));
    }
    return navButton() + QStringLiteral("QToolButton{font-size:38px; font-weight:800; text-align:center;}");
}

QString AppStyle::chipButton()
{
    const auto p = palette();
    return QStringLiteral(
        "QPushButton{background:%1; border:1px solid %2; border-radius:16px;"
        "padding:7px 14px; font-size:13px; font-weight:600; color:%3;}"
        "QPushButton:hover{background:%4; border-color:%5; color:%6;}"
        "QPushButton:pressed{background:%7; border-color:%8; color:%9;}"
        "QPushButton:checked{background:%7; border-color:%8; color:%9;}"
        "QPushButton:disabled{background:%10; color:%11; border-color:%12;}"
    ).arg(colorCss(p.inputBg), colorCss(p.inputBorder), colorCss(p.textPrimary), colorCss(p.statusBg),
           colorCss(p.chartAxis), colorCss(p.textPrimary), colorCss(p.accentSoft), colorCss(p.accent),
           colorCss(p.successText), colorCss(p.cardBg), colorCss(p.textMuted), colorCss(p.statusBorder));
}

QString AppStyle::utilityChipButton()
{
    const auto p = palette();
    if (isDarkTheme()) {
        return QStringLiteral(
            "QPushButton{background:%1; border:1px solid %2; border-radius:16px;"
            "padding:7px 14px; font-size:13px; font-weight:700; color:%3;}"
            "QPushButton:hover{background:%4; border-color:%5; color:%6;}"
            "QPushButton:pressed{background:%5; border-color:%5; color:#ffffff;}"
            "QPushButton:checked{background:%5; border-color:%5; color:#ffffff;}"
            "QPushButton:disabled{background:%7; color:%8; border-color:%2;}"
        ).arg(colorCss(p.surfaceBg), colorCss(p.inputBorder), colorCss(p.textPrimary),
               colorCss(p.accentSoft), colorCss(p.accent), colorCss(p.successText),
               colorCss(p.cardBg), colorCss(p.textMuted));
    }

    return QStringLiteral(
        "QPushButton{background:%1; border:1px solid %2; border-radius:16px;"
        "padding:7px 14px; font-size:13px; font-weight:700; color:%3;}"
        "QPushButton:hover{background:%4; border-color:%5; color:%6;}"
        "QPushButton:pressed{background:%5; border-color:%5; color:#ffffff;}"
        "QPushButton:checked{background:%5; border-color:%5; color:#ffffff;}"
        "QPushButton:disabled{background:%7; color:%8; border-color:%2;}"
    ).arg(colorCss(p.chartPlotBg), colorCss(p.chartPlotBorder), colorCss(p.textPrimary),
           colorCss(p.accentSoft), colorCss(p.accent), colorCss(p.textPrimary),
           colorCss(p.cardBg), colorCss(p.textMuted));
}

QString AppStyle::serialToggleButton()
{
    const auto p = palette();
    return QStringLiteral(
        "QPushButton{"
        "background:%1;"
        "color:#ffffff;"
        "border:none;"
        "border-radius:18px;"
        "padding:13px 24px;"
        "font-size:15px;"
        "font-weight:800;"
        "min-height:20px;"
        "}"
        "QPushButton:hover{background:%2;}"
        "QPushButton:pressed{background:%3;}"
        "QPushButton[running='true']{"
        "background:%4;"
        "color:#ffffff;"
        "padding:12px 26px;"
        "}"
        "QPushButton[running='true']:hover{background:%5;}"
        "QPushButton[running='true']:pressed{background:%6;}"
        "QPushButton:disabled{background:%7; color:%8; border:1px solid %7;}"
    ).arg(colorCss(p.accent), colorCss(p.accentHover), colorCss(p.accentPressed),
           colorCss(p.danger), colorCss(p.dangerHover), colorCss(p.dangerPressed),
           colorCss(p.chartAxis), colorCss(p.displayCardBg));
}

// ---------------------------------------------------------------------------
// Programmatic icons
// ---------------------------------------------------------------------------

QIcon AppStyle::parameterControlIcon(const QColor &color)
{
    QPixmap pixmap(28, 28);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(color);

    const int x1 = 8;
    const int x2 = 14;
    const int x3 = 20;

    painter.drawLine(QPointF(x1, 5), QPointF(x1, 23));
    painter.drawLine(QPointF(x2, 5), QPointF(x2, 23));
    painter.drawLine(QPointF(x3, 5), QPointF(x3, 23));

    painter.drawEllipse(QPointF(x1, 10), 2.4, 2.4);
    painter.drawEllipse(QPointF(x2, 18), 2.4, 2.4);
    painter.drawEllipse(QPointF(x3, 13), 2.4, 2.4);

    return QIcon(pixmap);
}

QIcon AppStyle::dataLoadIcon(const QColor &color)
{
    QPixmap pixmap(28, 28);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    QPainterPath filePath;
    filePath.moveTo(8, 4);
    filePath.lineTo(16, 4);
    filePath.lineTo(21, 9);
    filePath.lineTo(21, 24);
    filePath.lineTo(8, 24);
    filePath.closeSubpath();
    painter.drawPath(filePath);

    painter.drawLine(QPointF(16, 4), QPointF(16, 9));
    painter.drawLine(QPointF(16, 9), QPointF(21, 9));

    painter.drawLine(QPointF(14, 11), QPointF(14, 19));
    painter.drawLine(QPointF(10.5, 15.5), QPointF(14, 19));
    painter.drawLine(QPointF(17.5, 15.5), QPointF(14, 19));
    painter.drawLine(QPointF(10.5, 21.5), QPointF(17.5, 21.5));

    return QIcon(pixmap);
}
