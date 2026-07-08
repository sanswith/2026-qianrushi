// DisplayPanel.cpp
#include "DisplayPanel.h"
#include "AppStyle.h"
#include "CScanWidget.h"
#include "SignalPlotWidget.h"

#include <QCursor>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollBar>
#include <QSplitter>
#include <QVBoxLayout>
#include "StoragePathManager.h"

DisplayPanel::DisplayPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void DisplayPanel::buildUi()
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumWidth(360);
    setMinimumHeight(0);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Outer white card with rounded right corners
    auto *displayCard = new QFrame(this);
    m_displayCard = displayCard;
    displayCard->setMinimumHeight(0);
    displayCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    displayCard->setStyleSheet(AppStyle::displayCard());
    auto *cardLayout = new QVBoxLayout(displayCard);
    cardLayout->setContentsMargins(20, 20, 20, 20);
    cardLayout->setSpacing(14);

    // Header bar
    auto *headerBar    = new QFrame(displayCard);
    headerBar->setStyleSheet("QFrame{background:transparent; border:none;}");
    auto *headerLayout = new QHBoxLayout(headerBar);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(12);

    auto *titleLabel = new QLabel(QStringLiteral("实时显示区"), displayCard);
    titleLabel->setStyleSheet(AppStyle::pageTitle());
    headerLayout->addWidget(titleLabel, 1);

    auto *badgeLabel = new QLabel(QStringLiteral("实时工作台"), displayCard);
    badgeLabel->setStyleSheet(AppStyle::displayHeaderBadge());
    headerLayout->addWidget(badgeLabel, 0, Qt::AlignTop);
    cardLayout->addWidget(headerBar);

    // Vertical splitter: chart (top) + C-scan (bottom)
    m_displaySplitter = new QSplitter(Qt::Vertical, displayCard);
    m_displaySplitter->setObjectName("displaySplitter");
    m_displaySplitter->setHandleWidth(2);
    m_displaySplitter->setStyleSheet(
        "QSplitter::handle{background:transparent; height:2px;}"
        "QSplitter::handle:hover{background:transparent;}"
        );

    // --- Chart frame ---
    m_chartSurfaceFrame = new QFrame(m_displaySplitter);
    m_chartSurfaceFrame->setObjectName("chartSurfaceFrame");
    m_chartSurfaceFrame->setMinimumHeight(0);
    m_chartSurfaceFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_chartSurfaceFrame->setMouseTracking(true);
    m_chartSurfaceFrame->setStyleSheet(AppStyle::displaySurface(true));
    auto *chartLayout = new QVBoxLayout(m_chartSurfaceFrame);
    chartLayout->setContentsMargins(10, 10, 10, 10);
    chartLayout->setSpacing(0);

    m_chartView = new SignalPlotWidget(m_displaySplitter);
    m_chartView->setObjectName("chartView");
    m_chartView->setMinimumHeight(0);
    m_chartView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_chartView->setMouseTracking(true);
    m_chartView->setStyleSheet("SignalPlotWidget{background:transparent; border:none;}");
    chartLayout->addWidget(m_chartView);

    m_yAxisTopLabel = new QLabel(m_chartView);
    m_yAxisTopLabel->setObjectName("yAxisTopLabel");
    m_yAxisTopLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_yAxisTopLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    m_yAxisBottomLabel = new QLabel(m_chartView);
    m_yAxisBottomLabel->setObjectName("yAxisBottomLabel");
    m_yAxisBottomLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_yAxisBottomLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    // History scrollbar (floats inside chart widget)
    m_historyScrollBar = new QScrollBar(Qt::Horizontal, m_chartView);
    m_historyScrollBar->setObjectName("plotHistoryScrollBar");
    m_historyScrollBar->setFixedHeight(14);
    m_historyScrollBar->setCursor(Qt::PointingHandCursor);
    m_historyScrollBar->setVisible(false);
    m_historyScrollBar->setEnabled(false);
    m_historyScrollBar->setMouseTracking(true);
    m_historyScrollBar->setStyleSheet(AppStyle::historyScrollBar());
    m_historyScrollBar->raise();

    // ===========================================================================
    m_patternSurfaceFrame = new QFrame(m_displaySplitter);
    m_patternSurfaceFrame->setObjectName("patternSurfaceFrame");
    m_patternSurfaceFrame->setMinimumHeight(0);
    m_patternSurfaceFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_patternSurfaceFrame->setMouseTracking(true);
    m_patternSurfaceFrame->setStyleSheet(AppStyle::displaySurface(true)); // 复用图一外观
    auto *patternLayout = new QVBoxLayout(m_patternSurfaceFrame);
    patternLayout->setContentsMargins(10, 10, 10, 10);
    patternLayout->setSpacing(0);

    m_patternChartView = new SignalPlotWidget(m_displaySplitter);
    m_patternChartView->setObjectName("patternChartView");
    m_patternChartView->setMinimumHeight(0);
    m_patternChartView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_patternChartView->setMouseTracking(true);
    m_patternChartView->setStyleSheet("SignalPlotWidget{background:transparent; border:none;}");
    patternLayout->addWidget(m_patternChartView);

    m_patternScrollBar = new QScrollBar(Qt::Horizontal, m_patternChartView);
    m_patternScrollBar->setObjectName("patternHistoryScrollBar");
    m_patternScrollBar->setFixedHeight(14);
    m_patternScrollBar->setCursor(Qt::PointingHandCursor);
    m_patternScrollBar->setVisible(false);
    m_patternScrollBar->setEnabled(false);
    m_patternScrollBar->setMouseTracking(true);
    m_patternScrollBar->setStyleSheet(AppStyle::historyScrollBar());
    m_patternScrollBar->raise();

    // 重点：初始化时，默认隐藏图二外壳。此时 Splitter 内部只有两张图，比例完美
    m_patternSurfaceFrame->hide();
    // ===========================================================================


    // --- C-scan frame ---
    auto *cscanFrame = new QFrame(m_displaySplitter);
    cscanFrame->setObjectName("cscanSurfaceFrame");
    cscanFrame->setMinimumHeight(0);
    cscanFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    cscanFrame->setStyleSheet(AppStyle::displaySurface(false));
    auto *cscanLayout = new QVBoxLayout(cscanFrame);
    cscanLayout->setContentsMargins(10, 10, 10, 10);
    cscanLayout->setSpacing(0);

    m_cscanWidget = new CScanWidget(cscanFrame);
    m_cscanWidget->setObjectName("cscanWidget");
    m_cscanWidget->setMinimumHeight(0);
    m_cscanWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    cscanLayout->addWidget(m_cscanWidget);

    m_displaySplitter->addWidget(m_chartSurfaceFrame);  // 索引 0
    m_displaySplitter->addWidget(m_patternSurfaceFrame);  // 索引 1 (新插入中间)  ben
    m_displaySplitter->addWidget(cscanFrame);// 索引 2



    // 均衡配置三张图的弹性比例与初始分配高度 ben
    m_displaySplitter->setStretchFactor(0, 4);
    m_displaySplitter->setStretchFactor(1, 4);
    m_displaySplitter->setStretchFactor(2, 2);
    m_displaySplitter->setSizes({350, 350, 130});
    cardLayout->addWidget(m_displaySplitter, 1);
    // m_displaySplitter->setStretchFactor(0, 4);
    // m_displaySplitter->setStretchFactor(1, 1);
    // m_displaySplitter->setSizes({400, 100});
    // cardLayout->addWidget(m_displaySplitter, 1);

    // Status card
    auto *statusCard = new QFrame(displayCard);
    statusCard->setObjectName("statusCard");
    statusCard->setStyleSheet(AppStyle::statusCard());
    auto *statusLayout = new QHBoxLayout(statusCard);
    statusLayout->setContentsMargins(12, 8, 12, 8);
    statusLayout->setSpacing(12);

    m_statusLabel = new QLabel(QStringLiteral("状态：等待采集数据..."), statusCard);
    m_statusLabel->setStyleSheet(AppStyle::statusText());
    statusLayout->addWidget(m_statusLabel, 1);

    m_calibrateButton = new QPushButton(QStringLiteral("校准"), statusCard);
    m_calibrateButton->setStyleSheet(AppStyle::chipButton());
    m_calibrateButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_calibrateButton->setEnabled(false);
    statusLayout->addWidget(m_calibrateButton, 0, Qt::AlignRight | Qt::AlignVCenter);

    cardLayout->addWidget(statusCard);

    layout->addWidget(displayCard, 1);

    // Event filters so we can show/hide the scrollbar on hover
    m_chartSurfaceFrame->installEventFilter(this);
    m_chartView->installEventFilter(this);
    m_historyScrollBar->installEventFilter(this);
    m_cscanWidget->installEventFilter(this);

    // ==============================图2时间过滤器滚条联动===================================
    m_patternSurfaceFrame->installEventFilter(this);
    m_patternChartView->installEventFilter(this);
    m_patternScrollBar->installEventFilter(this);

    connect(m_patternScrollBar, &QScrollBar::valueChanged, this, [this](int value) {
        if (m_updatingScrollBar) return;
        emit historyScrollRequested(qMax<qint64>(0, value));
    });
    // ===========================================================================

    // Scrollbar drag → signal
    connect(m_historyScrollBar, &QScrollBar::valueChanged, this, [this](int value) {
        if (m_updatingScrollBar) return;
        emit historyScrollRequested(qMax<qint64>(0, value));
    });

    connect(m_calibrateButton, &QPushButton::clicked,
            this, &DisplayPanel::calibrateRequested);

    updateScrollBarGeometry();
    refreshTheme();
}

void DisplayPanel::refreshTheme()
{
    if (m_displayCard) {
        m_displayCard->setStyleSheet(AppStyle::displayCard());
    }
    if (m_chartSurfaceFrame) {
        m_chartSurfaceFrame->setStyleSheet(AppStyle::displaySurface(true));
    }
    if (QFrame *cscanFrame = findChild<QFrame *>("cscanSurfaceFrame")) {
        cscanFrame->setStyleSheet(AppStyle::displaySurface(false));
    }
    if (m_historyScrollBar) {
        m_historyScrollBar->setStyleSheet(AppStyle::historyScrollBar());
    }

    // ==================================图2主题更新===================================
    if (m_patternSurfaceFrame) m_patternSurfaceFrame->setStyleSheet(AppStyle::displaySurface(true));
    if (m_patternScrollBar)    m_patternScrollBar->setStyleSheet(AppStyle::historyScrollBar());
    // ===========================================================================

    if (QFrame *statusCard = findChild<QFrame *>("statusCard")) {
        statusCard->setStyleSheet(AppStyle::statusCard());
    }
    if (m_statusLabel) {
        m_statusLabel->setStyleSheet(AppStyle::statusText());
    }
    const auto palette = AppStyle::palette();
    const QString axisRangeStyle = QStringLiteral(
                                       "QLabel{background:transparent; border:none; color:%1; font-size:12px; font-weight:600; padding:0 2px;}"
                                       ).arg(palette.chartLabel.name(QColor::HexArgb));
    if (m_yAxisTopLabel) {
        m_yAxisTopLabel->setStyleSheet(axisRangeStyle);
    }
    if (m_yAxisBottomLabel) {
        m_yAxisBottomLabel->setStyleSheet(axisRangeStyle);
    }
    if (m_calibrateButton) {
        m_calibrateButton->setStyleSheet(AppStyle::chipButton());
    }
    if (m_cscanWidget) {
        m_cscanWidget->applyTheme();
    }
}

void DisplayPanel::setCalibrateButtonEnabled(bool enabled)
{
    if (!m_calibrateButton) {
        return;
    }
    m_calibrateButton->setEnabled(enabled);
}

void DisplayPanel::connectChartSignals()
{
    if (m_chartView) {
        connect(m_chartView, &SignalPlotWidget::plotRectChanged, this, [this]() {
            syncPlotAreas();
        });
    }
}

// ---------------------------------------------------------------------------
// History scrollbar management
// ---------------------------------------------------------------------------

void DisplayPanel::updateHistoryScrollBar(qint64 latest, int windowSize,
                                          qint64 viewStartIndex, bool running)
{
    if (!m_historyScrollBar) return;

    const qint64 maxStartIndex = qMax<qint64>(0, latest - windowSize + 1);
    const bool hasHistory      = maxStartIndex > 0;

    m_updatingScrollBar = true;
    if (!hasHistory) {
        m_historyScrollBar->setRange(0, 0);
        m_historyScrollBar->setPageStep(windowSize);
        m_historyScrollBar->setSingleStep(1);
        m_historyScrollBar->setValue(0);
        m_historyScrollBar->setEnabled(false);

        // ===========================================================================
        if (m_patternScrollBar) {
            m_patternScrollBar->setRange(0, 0);
            m_patternScrollBar->setPageStep(windowSize);
            m_patternScrollBar->setSingleStep(1);
            m_patternScrollBar->setValue(0);
            m_patternScrollBar->setEnabled(false);
        }
        // ===========================================================================
    } else {
        const int maxStart = int(maxStartIndex);

        m_historyScrollBar->setRange(0, maxStart);
        m_historyScrollBar->setPageStep(windowSize);
        m_historyScrollBar->setSingleStep(qMax(1, windowSize / 20));
        m_historyScrollBar->setValue(
            int(qBound<qint64>(0, viewStartIndex, qint64(maxStart))));
        Q_UNUSED(running);
        // 允许采集中也能从最右侧进入历史回溯；是否跟随最新数据由上层视图状态控制。
        m_historyScrollBar->setEnabled(true);
        const int currentVal = int(qBound<qint64>(0, viewStartIndex, qint64(maxStart))); // ben
        // ===========================================================================
        if (m_patternScrollBar) {
            m_patternScrollBar->setRange(0, maxStart);
            m_patternScrollBar->setPageStep(windowSize);
            m_patternScrollBar->setSingleStep(qMax(1, windowSize / 20));
            m_patternScrollBar->setValue(currentVal);
            m_patternScrollBar->setEnabled(true);
        }
        // ===========================================================================
    }
    m_updatingScrollBar = false;

    refreshScrollBarVisibility();
}
void DisplayPanel::syncPlotAreas()
{

    if (!m_chartView || !m_cscanWidget || !m_patternChartView) return; //

    const QRect plotArea = m_chartView->plotRect(); //
    if (!plotArea.isValid() || plotArea.width() <= 1 || plotArea.height() <= 1) return; //

    const QRect chartRect = m_chartView->rect(); //
    const int left  = qMax(0, plotArea.left() - chartRect.left()); //
    const int right = qMax(0, chartRect.right() - plotArea.right()); //

    m_cscanWidget->setPlotMargins(left, 0, right, 0); //

    QCPRange xRange = m_chartView->xAxis->range(); //
    m_cscanWidget->syncXAxisRange(xRange.lower, xRange.upper); //

    // 只有当开启滤波、图二展开显现时，才去对齐时间轴并同步刷新
    if (m_patternSurfaceFrame && m_patternSurfaceFrame->isVisible() && m_patternChartView) {

        // 1. 横轴死锁（时间轴同步）：确保任何场景下，图二和图一左右视野严格对齐
        m_patternChartView->xAxis->setRange(xRange.lower, xRange.upper); //

        // 🔒 纵轴自适应放开：绝不在这里同步 Y 轴，各图纵轴完全独立。

        // 2. 🌟【核心修复闸门】：识别当前系统是处于“实时采集模式”还是“历史回溯模式”
        bool isLiveAcquisitionRunning = false;

        // 判定法：如果图二已经有了波形通道，且内部已经有实时点在跟着跑了，为了防止被图一强行篡改，直接拦截覆盖
        if (m_patternChartView->graphCount() > 0 && !m_patternChartView->graph(0)->data()->isEmpty()) {
            isLiveAcquisitionRunning = true;
        }

        // 🔒 斩断实时强行克隆：只有当处于【停止采集、离线加载大 CSV 拖动历史滚动条】场景下，才允许同步历史指针
        if (!isLiveAcquisitionRunning) {
            int graphCount = m_chartView->graphCount(); //
            for (int i = 0; i < graphCount; ++i) { //
                if (m_patternChartView->graphCount() <= i) { //
                    m_patternChartView->addGraph(); //
                    QColor color;
                    color.setHsv((i * 41) % 360, 150, 210); //
                    m_patternChartView->graph(i)->setPen(QPen(color, m_chartView->graph(i)->pen().widthF())); //
                }

                // 纯离线场景回溯下才克隆
                if (m_chartView->graph(i)->data()) { //
                    *(m_patternChartView->graph(i)->data()) = *(m_chartView->graph(i)->data()); //
                }

                m_patternChartView->graph(i)->setVisible(m_chartView->graph(i)->visible()); //
            }
        }

        // 3. 纵轴独立自适应：遍历图二可见曲线，根据其自身幅值自适应调节纵轴
        bool foundVisibleGraph = false; //
        for (int i = 0; i < m_patternChartView->graphCount(); ++i) { //
            if (m_patternChartView->graph(i)->visible()) { //
                m_patternChartView->graph(i)->rescaleValueAxis(foundVisibleGraph); //
                foundVisibleGraph = true; //
            }
        }

        if (!foundVisibleGraph) { //
            m_patternChartView->yAxis->setRange(-100.0, 100.0); //
        }

        // 驱动图二画布独立刷新重绘
        m_patternChartView->replot(); //
    }

    updateScrollBarGeometry(); //
    updateYAxisRangeGeometry(); //
    refreshScrollBarVisibility(); //
}

void DisplayPanel::updateScrollBarGeometry()
{
    // if (!m_historyScrollBar || !m_chartView) return;
    if (!m_historyScrollBar || !m_chartView || !m_patternScrollBar || !m_patternChartView) return; // 三图校验  ben

    const QRect chartRect = m_chartView->rect();
    const QRect plotArea  = m_chartView->plotRect();
    if (!chartRect.isValid() || !plotArea.isValid()) return;

    const int left   = qMax(8, plotArea.left());
    const int right  = qMin(chartRect.width() - 8, plotArea.right());
    const int width  = qMax(60, right - left);
    const int barH   = m_historyScrollBar->height();
    const int y = qBound(0,
                         plotArea.bottom() - barH - 10,
                         qMax(0, chartRect.height() - barH - 2));

    m_historyScrollBar->setGeometry(left, y, width, barH);
    m_historyScrollBar->raise();

    // ===========================================================================
    m_patternScrollBar->setGeometry(left, y, width, barH);
    m_patternScrollBar->raise();
    // ===========================================================================
}

void DisplayPanel::updateYAxisRangeGeometry()
{
    if (!m_chartView || !m_yAxisTopLabel || !m_yAxisBottomLabel) return;

    const QRect chartRect = m_chartView->rect();
    const QRect plotArea  = m_chartView->plotRect();
    if (!chartRect.isValid() || !plotArea.isValid()) return;

    const int labelWidth = qMax(56, chartRect.width() / 8);
    const int labelHeight = 18;
    const int x = qMin(chartRect.width() - labelWidth - 4, plotArea.right() + 4);
    const int topY = qBound(0, plotArea.top() - labelHeight / 2, qMax(0, chartRect.height() - labelHeight));
    const int bottomY = qBound(0, plotArea.bottom() - labelHeight / 2, qMax(0, chartRect.height() - labelHeight));

    m_yAxisTopLabel->setGeometry(x, topY, labelWidth, labelHeight);
    m_yAxisBottomLabel->setGeometry(x, bottomY, labelWidth, labelHeight);
    m_yAxisTopLabel->raise();
    m_yAxisBottomLabel->raise();
}

void DisplayPanel::setYAxisRangeLabels(double minValue, double maxValue)
{
    if (!m_yAxisTopLabel || !m_yAxisBottomLabel) {
        return;
    }

    m_yAxisTopLabel->setText(QString::number(maxValue, 'f', 1));
    m_yAxisBottomLabel->setText(QString::number(minValue, 'f', 1));
    updateYAxisRangeGeometry();
}

void DisplayPanel::setScrollBarVisible(bool visible)
{
    if (!m_historyScrollBar || m_historyScrollBar->isVisible() == visible) return;
    if (visible) updateScrollBarGeometry();
    m_historyScrollBar->setVisible(visible);
}

void DisplayPanel::refreshScrollBarVisibility()
{
    // if (!m_historyScrollBar || !m_chartView || !m_chartSurfaceFrame) return;
    if (!m_historyScrollBar || !m_chartView || !m_chartSurfaceFrame || !m_patternScrollBar || !m_patternChartView) return;// ben

    const bool hasScrollable =
        m_historyScrollBar->maximum() > m_historyScrollBar->minimum();
    if (!hasScrollable || !m_historyScrollBar->isEnabled()) {
        setScrollBarVisible(false);
        m_patternScrollBar->setVisible(false); // ben
        return;
    }

    updateScrollBarGeometry();

    bool show = m_historyScrollBar->underMouse();
    if (!show && m_chartView->underMouse()) {
        const QPoint localPos = m_chartView->mapFromGlobal(QCursor::pos());
        const QRect  barRect  = m_historyScrollBar->geometry();
        const int    triggerTop    = qMax(0, barRect.top() - 18);
        const int    triggerBottom = qMin(m_chartView->height(), barRect.bottom() + 12);
        show = (localPos.y() >= triggerTop && localPos.y() <= triggerBottom);
    }
    if (!show && m_chartSurfaceFrame->underMouse()) {
        const QPoint framePos       = m_chartSurfaceFrame->mapFromGlobal(QCursor::pos());
        const QPoint viewportTL     = m_chartView->mapTo(m_chartSurfaceFrame, QPoint(0, 0));
        const QRect  barRect        = m_historyScrollBar->geometry().translated(viewportTL);
        const QRect  triggerRect    = barRect.adjusted(0, -18, 0, 12);
        show = triggerRect.contains(framePos);
    }

    setScrollBarVisible(show);

    // ===========================================================================
    bool showPatternBar = m_patternScrollBar->underMouse();
    if (!showPatternBar && m_patternChartView->underMouse()) {
        const QPoint localPos = m_patternChartView->mapFromGlobal(QCursor::pos());
        const QRect  barRect  = m_patternScrollBar->geometry();
        const int    triggerTop    = qMax(0, barRect.top() - 18);
        const int    triggerBottom = qMin(m_patternChartView->height(), barRect.bottom() + 12);
        showPatternBar = (localPos.y() >= triggerTop && localPos.y() <= triggerBottom);
    }
    if (!showPatternBar && m_patternSurfaceFrame->underMouse()) {
        const QPoint framePos       = m_patternSurfaceFrame->mapFromGlobal(QCursor::pos());
        const QPoint viewportTL     = m_patternChartView->mapTo(m_patternSurfaceFrame, QPoint(0, 0));
        const QRect  barRect        = m_patternScrollBar->geometry().translated(viewportTL);
        const QRect  triggerRect    = barRect.adjusted(0, -18, 0, 12);
        showPatternBar = triggerRect.contains(framePos);
    }
    if (m_patternScrollBar->isVisible() != showPatternBar) {
        m_patternScrollBar->setVisible(showPatternBar);
    }
    // ===========================================================================
}

// ---------------------------------------------------------------------------
// Event filter — hover triggers scrollbar show/hide
// ---------------------------------------------------------------------------

bool DisplayPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_chartView             ||
        watched == m_chartSurfaceFrame     ||
        watched == m_historyScrollBar)
    {
        switch (event->type()) {
        case QEvent::Enter:
        case QEvent::MouseMove:
        case QEvent::HoverMove:
        case QEvent::Leave:
            refreshScrollBarVisibility();
            break;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}



//  供给外界控制“图二动态显示/隐藏”的控制槽
// ===========================================================================
void DisplayPanel::setPatternViewVisible(bool visible)
{
    if (!m_patternSurfaceFrame || !m_displaySplitter) return;

    // 如果当前显隐状态已经是目标状态，直接跳过，防止频繁闪烁
    if (m_patternSurfaceFrame->isVisible() == visible) return;

    // 动态控制显隐
    m_patternSurfaceFrame->setVisible(visible);

    // 核心：当分屏器内部的控件显示状态改变后，重新微调分配尺寸
    if (visible) {
        // 三图模式：图一占 40%，图二占 40%，C扫占 20%
        m_displaySplitter->setSizes({315, 315, 270});

    } else {
        // 双图模式：图一占 65%，C扫占 35%
        m_displaySplitter->setSizes({585, 0, 315});
    }

    // 同步触发一次视窗重绘对齐
    syncPlotAreas();
}
// ===========================================================================





void DisplayPanel::appendPatternData(qint64 frameIndex, const QList<double> &processedValues, bool filterEnabled)
{
    // 🔒 绘图拦截闸门：如果没开滤波，或者图二外壳未显示，则不进行任何计算与重绘，节省开销
    if (!filterEnabled || !m_patternSurfaceFrame || !m_patternSurfaceFrame->isVisible() || !m_patternChartView || !m_chartView) {
        return;
    }

    int cSize = processedValues.size();
    for (int i = 0; i < cSize; ++i) {
        // 1. 如果图二线条数量不够，动态进行通道线样式配置（完美对齐图一）
        if (m_patternChartView->graphCount() <= i) {
            m_patternChartView->addGraph();
            QColor color;
            color.setHsv((i * 41) % 360, 150, 210);
            m_patternChartView->graph(i)->setPen(QPen(color, StoragePathManager::curveLineWidth()));
        }

        // 2. 独立追加低通滤波后的低频温和信号点
        m_patternChartView->graph(i)->addData(static_cast<double>(frameIndex), processedValues[i]);

        // 3. 完美解决 MainWindow 跨作用域报错：直接在内部同步图一对应通道的隐藏/显示状态
        if (m_chartView->graph(i)) {
            m_patternChartView->graph(i)->setVisible(m_chartView->graph(i)->visible());
        }
    }

    // 4. 纵轴不锁死自适应：根据图二自身可见线条的幅值调节纵轴范围，充满画布
    bool foundVisible = false;
    for (int i = 0; i < m_patternChartView->graphCount(); ++i) {
        if (m_patternChartView->graph(i)->visible()) {
            m_patternChartView->graph(i)->rescaleValueAxis(foundVisible);
            foundVisible = true;
        }
    }
    if (!foundVisible) {
        m_patternChartView->yAxis->setRange(-100.0, 100.0);
    }

    // 5. 驱动图二画布独立刷新
    m_patternChartView->replot();
}