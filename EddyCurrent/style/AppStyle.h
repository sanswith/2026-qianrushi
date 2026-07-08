// AppStyle.h
#ifndef APPSTYLE_H
#define APPSTYLE_H

#include <QColor>
#include <QIcon>
#include <QString>
#include <Qt>

namespace AppTheme {
enum Mode {
    Light,
    Dark
};

struct Palette {
    QColor windowBg;
    QColor panelBg;
    QColor displayCardBg;
    QColor surfaceBg;
    QColor cardBg;
    QColor cardBorder;
    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;
    QColor accent;
    QColor accentHover;
    QColor accentPressed;
    QColor accentSoft;
    QColor successText;
    QColor danger;
    QColor dangerHover;
    QColor dangerPressed;
    QColor inputBg;
    QColor inputBorder;
    QColor inputHoverBorder;
    QColor inputFocusBorder;
    QColor inputFocusBg;
    QColor splitter;
    QColor statusBg;
    QColor statusBorder;
    QColor scrollGroove;
    QColor scrollHandle;
    QColor scrollHandleHover;
    QColor chartGrid;
    QColor chartAxis;
    QColor chartLabel;
    QColor chartPlotBg;
    QColor chartPlotBorder;
    QColor cscanBg;
    QColor cscanBorder;
};
}

// Central repository for all stylesheet strings and programmatic icons.
// All methods are static — no instances needed.
class AppStyle
{
public:
    AppStyle() = delete;

    static AppTheme::Mode currentThemeMode();
    static bool isDarkTheme();
    static AppTheme::Palette palette(AppTheme::Mode mode = currentThemeMode());

    // --- Surface / container styles ---
    static QString displaySurface(bool topCard);
    static QString card();
    static QString navPanel();
    static QString paramPanel();
    static QString displayCard();
    static QString transparentFrame();
    static QString scrollArea();
    static QString statusCard();
    static QString statusText();
    static QString historyScrollBar();
    static QString splitterHandle(Qt::Orientation orientation, int thickness = 1);
    static QString noticeText(bool isError);
    static QString settingsInputRow();
    static QString optionCard();
    static QString insetCard();

    // --- Text label styles ---
    static QString pageTitle();
    static QString sectionTitle();
    static QString sectionHint();
    static QString formLabel(bool prominent = false);
    static QString mutedHintText();
    static QString panelHeaderTitle();
    static QString panelHeaderMeta();
    static QString displayHeaderBadge();

    // --- Input widget styles ---
    static QString inputField();
    static QString searchBox();
    static QString channelCheckBox(const QColor &accentColor);

    // --- Button styles ---
    static QString navButton();
    static QString brandButton();
    static QString navAcquireButton(bool running);
    static QString chipButton();
    static QString utilityChipButton();
    static QString serialToggleButton();

    // --- Programmatic icons ---
    static QIcon parameterControlIcon(const QColor &color = QColor("#6b7280"));
    static QIcon dataLoadIcon(const QColor &color = QColor("#6b7280"));
};

#endif // APPSTYLE_H
