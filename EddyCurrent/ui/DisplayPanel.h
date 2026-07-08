// DisplayPanel.h
#ifndef DISPLAYPANEL_H
#define DISPLAYPANEL_H

#include <QtGlobal>
#include <QWidget>

class QFrame;
class QLabel;
class QPushButton;
class QScrollBar;
class QSplitter;
class CScanWidget;
class SignalPlotWidget;

// Main display area widget.
// Owns the waveform chart view, C-scan widget, history scrollbar, and status label.
// Manages the visual synchronisation between chart plot area and C-scan margins.
class DisplayPanel : public QWidget
{
    Q_OBJECT
public:
    explicit DisplayPanel(QWidget *parent = nullptr);

    SignalPlotWidget *chartView() const { return m_chartView; }
    CScanWidget *cscanWidget() const { return m_cscanWidget; }
    QLabel      *statusLabel() const { return m_statusLabel; }

    // ========================允许 MainWindow 获取图二指针进行实时数据追加=================================
    SignalPlotWidget *patternChartView() const { return m_patternChartView; }

    // Must be called after the plot widgets are fully constructed so plot-rect
    // changes trigger C-scan margin sync correctly.
    void connectChartSignals();

    // Call after data or window-size changes to recompute scrollbar state.
    // latest        – highest frame index in the store (-1 = empty)
    // windowSize    – number of frames shown at once (X range)
    // viewStartIndex – first frame currently visible
    // running       – true while serial acquisition is active
    void updateHistoryScrollBar(qint64 latest, int windowSize,
                                qint64 viewStartIndex, bool running);

    // Align C-scan horizontal margins to the chart's plot area.
    void syncPlotAreas();
    void refreshTheme();
    void setCalibrateButtonEnabled(bool enabled);
    void setYAxisRangeLabels(double minValue, double maxValue);

    void setPatternViewVisible(bool visible); //ben

    void appendPatternData(qint64 frameIndex, const QList<double> &processedValues, bool filterEnabled); // ben

signals:
    // Emitted when the user drags the history scrollbar; carries the desired
    // first-visible frame index.
    void historyScrollRequested(qint64 startIndex);
    void calibrateRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildUi();
    void updateScrollBarGeometry();
    void updateYAxisRangeGeometry();
    void refreshScrollBarVisibility();
    void setScrollBarVisible(bool visible);

    SignalPlotWidget *m_chartView     = nullptr;
    CScanWidget *m_cscanWidget        = nullptr;
    QScrollBar  *m_historyScrollBar   = nullptr;
    QLabel      *m_statusLabel        = nullptr;
    QLabel      *m_yAxisTopLabel      = nullptr;
    QLabel      *m_yAxisBottomLabel   = nullptr;
    QPushButton *m_calibrateButton    = nullptr;
    QFrame      *m_displayCard        = nullptr;
    QFrame      *m_chartSurfaceFrame  = nullptr;
    QSplitter   *m_displaySplitter    = nullptr;

    bool m_updatingScrollBar = false;

    // ===========================添加第二份子图====================================
    QFrame* m_patternSurfaceFrame = nullptr; // 第二张图的外壳 Frame
    SignalPlotWidget* m_patternChartView    = nullptr; // 第二张特征趋势图实体
    QScrollBar* m_patternScrollBar    = nullptr; // 第二张图配套的悬浮历史滚动条
    // ===========================================================================

};

#endif // DISPLAYPANEL_H
