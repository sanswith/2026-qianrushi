#include "ViewStateController.h"

#include "CScanWidget.h"
#include "FrameRecord.h"
#include "FrameProcessingService.h"
#include "IFrameSource.h"
#include "RealTimePlotter.h"
#include "SignalPlotWidget.h"
#include "SignalFilterProcessor.h"

#include <QEvent>
#include <QMouseEvent>
#include <QTimer>

ViewStateController::ViewStateController(QObject *parent)
    : QObject(parent)
{
    m_dragThrottleTimer = new QTimer(this);
    m_dragThrottleTimer->setSingleShot(true);
    m_dragThrottleTimer->setInterval(kDragThrottleIntervalMs);
    connect(m_dragThrottleTimer, &QTimer::timeout, this, [this]() {
        if (m_pendingDeltaX != 0) {
            shiftHistoryByPixels(m_pendingDeltaX, m_pendingWidgetWidth);
            m_pendingDeltaX = 0;
        }
    });
}

// void ViewStateController::setDependencies(RealTimePlotter *plotter, CScanWidget *cscanWidget, IFrameSource *source)
// {
//     m_plotter = plotter;
//     m_cscanWidget = cscanWidget;
//     m_frameSource = source;
//     m_liveFrameSource = source;
// }


void ViewStateController::setDependencies(RealTimePlotter *plotter,
                                          RealTimePlotter *patternPlotter,
                                          CScanWidget *cscanWidget,
                                          IFrameSource *source)
{
    m_plotter = plotter;
    m_patternPlotter = patternPlotter;
    m_cscanWidget = cscanWidget;
    m_frameSource = source;
    m_liveFrameSource = source;
}



void ViewStateController::setFrameSource(IFrameSource *source)
{
    m_frameSource = source;
    m_cachedFrameSource = nullptr;
    m_cachedReadStart = -1;
    m_cachedReadEnd = -1;
    m_cachedLatest = -1;
    m_cachedFrames.clear();
    m_lastAppliedSource = nullptr;
    m_lastAppliedStart = -1;
    m_lastAppliedEnd = -1;
    m_lastAppliedLatest = -1;
}

void ViewStateController::setFilterProcessor(SignalFilterProcessor *processor)
{
    m_filterProcessor = processor;
}

void ViewStateController::setXRange(int xRange)
{
    if (xRange > 0) {
        m_lastXRange = xRange;
    }
}

int ViewStateController::xRange() const
{
    return m_lastXRange;
}

void ViewStateController::setViewEndIndex(qint64 viewEndIndex)
{
    m_viewEndIndex = viewEndIndex;
}

qint64 ViewStateController::latestFrameIndex() const
{
    if (!m_frameSource) {
        return -1;
    }
    return m_frameSource->latestFrameIndex();
}

bool ViewStateController::currentViewRange(qint64 &startIndex, qint64 &endIndex) const
{
    if (!m_frameSource) {
        return false;
    }

    const qint64 latest = m_frameSource->latestFrameIndex();
    if (latest < 0) {
        return false;
    }

    const int windowSize = qMax(1, m_lastXRange);
    const bool followLatest = !m_plotter || m_plotter->isFollowingLatest();
    const qint64 effectiveEnd = (followLatest || m_viewEndIndex < 0)
                                    ? latest
                                    : qMin(m_viewEndIndex, latest);

    endIndex = effectiveEnd;
    startIndex = effectiveEnd - windowSize + 1;
    return true;
}

QList<FrameRecord> ViewStateController::readWindowFrames(qint64 startIndex, qint64 endIndex, bool allowCache)
{
    if (!m_frameSource || startIndex > endIndex) {
        return {};
    }

    const qint64 latest = m_frameSource->latestFrameIndex();
    if (allowCache &&
        m_cachedFrameSource == m_frameSource &&
        m_cachedReadStart == startIndex &&
        m_cachedReadEnd == endIndex &&
        m_cachedLatest == latest) {
        return m_cachedFrames;
    }

    QList<FrameRecord> frames = m_frameSource->readRange(startIndex, endIndex);
    m_cachedFrameSource = m_frameSource;
    m_cachedReadStart = startIndex;
    m_cachedReadEnd = endIndex;
    m_cachedLatest = latest;
    m_cachedFrames = frames;
    return frames;
}

// QList<FrameRecord> ViewStateController::applyFilterToFrames(const QList<FrameRecord> &frames)
// {
//     QList<FrameRecord> processedFrames = frames;

//     if (!m_filterProcessor || !m_filterProcessor->isEnabled() || processedFrames.isEmpty()) {
//         return processedFrames;
//     }

//     // 最小处理帧数限制：
//     // 当前窗口内的数据帧数不足该值时，不执行滤波/信号处理算法
//     constexpr int kMinimumProcessingFrameCount = 200;

//     if (processedFrames.size() < kMinimumProcessingFrameCount) {
//         return processedFrames;
//     }

//     m_filterProcessor->reset();

//     for (int i = 0; i < processedFrames.size(); ++i) {
//         processedFrames[i].values =
//             m_filterProcessor->processFrame(processedFrames[i].values);
//     }

//     return processedFrames;
// }


QList<FrameRecord> ViewStateController::applyFilterToFrames(const QList<FrameRecord> &frames)
{
    return FrameProcessingService::processForDisplay(frames, m_filterProcessor);

#if 0
    QList<FrameRecord> processedFrames = frames;

    if (processedFrames.isEmpty()) {
        return processedFrames;
    }

    // 继续沿用原来的“滤波开关”控制 DetectPattern 是否执行。
    // 滤波关闭：图二/C扫显示原始数据。
    // 滤波开启：图二/C扫显示 DetectPattern 结果。
    if (!m_filterProcessor || !m_filterProcessor->isEnabled()) {
        return processedFrames;
    }

    const int frameCount = processedFrames.size();
    const int channelCount = processedFrames.first().values.size();

    // 点数不足 200，直接返回原始数据
    if (frameCount < DetectPattern::minimumPointCount()) {
        return processedFrames;
    }

    // 通道数不足 16，直接返回原始数据
    if (channelCount < DetectPattern::requiredChannelCount()) {
        return processedFrames;
    }

    // 检查所有帧的通道数是否一致
    for (const FrameRecord &frame : processedFrames) {
        if (frame.values.size() != channelCount) {
            return processedFrames;
        }
    }

    // -------------------------------------------------
    // 当前 FrameRecord 数据格式：
    //
    //   processedFrames[t].values[ch]
    //
    // 即：
    //
    //   N × C
    //
    // DetectPattern::runCN() 需要：
    //
    //   dataCN[ch][t]
    //
    // 即：
    //
    //   C × N
    // -------------------------------------------------
    QVector<QVector<double>> dataCN(
        channelCount,
        QVector<double>(frameCount, 0.0)
        );

    for (int t = 0; t < frameCount; ++t) {
        const auto &values = processedFrames[t].values;

        for (int ch = 0; ch < channelCount; ++ch) {
            dataCN[ch][t] = values[ch];
        }
    }

    // DetectPattern 参数
    constexpr int forwardDirection = 1;
    constexpr int minInterval = 3;
    constexpr int maxInterval = 80;

    QVector<QVector<double>> outputCN =
        DetectPattern::runCN(
            dataCN,
            forwardDirection,
            minInterval,
            maxInterval
            );

    // 输出尺寸校验，防止异常输出影响显示
    if (outputCN.size() != channelCount) {
        return processedFrames;
    }

    for (int ch = 0; ch < channelCount; ++ch) {
        if (outputCN[ch].size() != frameCount) {
            return processedFrames;
        }
    }

    // -------------------------------------------------
    // DetectPattern 输出格式：
    //
    //   outputCN[ch][t]
    //
    // 转回 FrameRecord：
    //
    //   processedFrames[t].values[ch]
    // -------------------------------------------------
    for (int t = 0; t < frameCount; ++t) {
        for (int ch = 0; ch < channelCount; ++ch) {
            processedFrames[t].values[ch] = outputCN[ch][t];
        }
    }

    return processedFrames;
#endif
}




void ViewStateController::refreshHistoryWindow(bool forceLatestEnd)
{
    if (!m_plotter || !m_cscanWidget || !m_frameSource) return;

    const qint64 latest = m_frameSource->latestFrameIndex();
    if (latest < 0) return;

    if (forceLatestEnd || m_viewEndIndex < 0) {
        m_viewEndIndex = latest;
    } else {
        m_viewEndIndex = qMin(m_viewEndIndex, latest);
    }

    const int windowSize = qMax(1, m_lastXRange);
    const qint64 viewEnd = m_viewEndIndex;
    const qint64 viewStart = viewEnd - windowSize + 1;
    const qint64 readStart = qMax<qint64>(0, viewStart);

    if (!forceLatestEnd &&
        m_lastAppliedSource == m_frameSource &&
        m_lastAppliedStart == viewStart &&
        m_lastAppliedEnd == viewEnd &&
        m_lastAppliedLatest == latest) {
        return;
    }

    // QList<FrameRecord> frames = applyFilterToFrames(readWindowFrames(readStart, viewEnd, !forceLatestEnd));
    // m_plotter->setHistoryWindow(frames, viewStart, viewEnd);
    // const bool isLatestLiveWindow =
    //     (m_frameSource == m_liveFrameSource) && (viewEnd >= latest);
    // if (isLatestLiveWindow) {
    //     m_cscanWidget->setRealtimeWindow(frames, viewStart, viewEnd);
    //     m_plotter->resyncLatestView();
    // } else {
    //     m_cscanWidget->setHistoryWindow(frames, viewStart, viewEnd);
    // }

 // =======================================================
    const QList<FrameRecord> rawFrames =
        readWindowFrames(readStart, viewEnd, !forceLatestEnd);

    const QList<FrameRecord> displayFrames =
        applyFilterToFrames(rawFrames);

    // 图一：始终绘制原始数据
    m_plotter->setHistoryWindow(rawFrames, viewStart, viewEnd);

    // 图二：与图三绑定，使用 displayFrames
    if (m_patternPlotter) {
        m_patternPlotter->setHistoryWindow(displayFrames, viewStart, viewEnd);
    }

    const bool isLatestLiveWindow =
        (m_frameSource == m_liveFrameSource) && (viewEnd >= latest);

    if (isLatestLiveWindow) {
        // C 扫图：仍然根据滤波开关显示滤波/原始数据
        m_cscanWidget->setRealtimeWindow(displayFrames, viewStart, viewEnd);

        // 图一保持跟随最新，但数据仍然是 rawFrames
        m_plotter->resyncLatestView();
    } else {
        // 历史 C 扫图：仍然根据滤波开关显示滤波/原始数据
        m_cscanWidget->setHistoryWindow(displayFrames, viewStart, viewEnd);
    }
    //===========================================================
    m_lastAppliedSource = m_frameSource;
    m_lastAppliedStart = viewStart;
    m_lastAppliedEnd = viewEnd;
    m_lastAppliedLatest = latest;
}

// void ViewStateController::refreshPlotWindowFromStoreToLatest()
// {
//     if (!m_plotter || !m_frameSource) return;

//     const qint64 latest = m_frameSource->latestFrameIndex();
//     if (latest < 0) return;

//     const int windowSize = qMax(1, m_lastXRange);
//     const qint64 viewStart = latest - windowSize + 1;
//     const qint64 readStart = qMax<qint64>(0, viewStart);
//     QList<FrameRecord> frames = applyFilterToFrames(readWindowFrames(readStart, latest, true));
//     m_plotter->setHistoryWindow(frames, viewStart, latest);
//     m_plotter->resyncLatestView();
// }

//================================================================
// void ViewStateController::refreshPlotWindowFromStoreToLatest()
// {
//     if (!m_plotter || !m_frameSource) return;

//     const qint64 latest = m_frameSource->latestFrameIndex();
//     if (latest < 0) return;

//     const int windowSize = qMax(1, m_lastXRange);
//     const qint64 viewStart = latest - windowSize + 1;
//     const qint64 readStart = qMax<qint64>(0, viewStart);

//     // 图一始终使用原始数据
//     const QList<FrameRecord> rawFrames =
//         readWindowFrames(readStart, latest, true);

//     m_plotter->setHistoryWindow(rawFrames, viewStart, latest);
//     m_plotter->resyncLatestView();
// }

void ViewStateController::refreshPlotWindowFromStoreToLatest()
{
    if (!m_plotter || !m_frameSource) return;

    const qint64 latest = m_frameSource->latestFrameIndex();
    if (latest < 0) return;

    const int windowSize = qMax(1, m_lastXRange);
    const qint64 viewStart = latest - windowSize + 1;
    const qint64 readStart = qMax<qint64>(0, viewStart);

    const QList<FrameRecord> rawFrames =
        readWindowFrames(readStart, latest, true);

    const QList<FrameRecord> displayFrames =
        applyFilterToFrames(rawFrames);

    // 图一：原始数据
    m_plotter->setHistoryWindow(rawFrames, viewStart, latest);
    m_plotter->resyncLatestView();

    // 图二：显示数据
    if (m_patternPlotter) {
        m_patternPlotter->setHistoryWindow(displayFrames, viewStart, latest);
        m_patternPlotter->resyncLatestView();
    }

    // 图三：C 扫，与图二同源
    if (m_cscanWidget) {
        m_cscanWidget->setRealtimeWindow(displayFrames, viewStart, latest);
    }
}

//================================================================

// void ViewStateController::refreshCScanWindowFromStore()
// {
//     if (!m_cscanWidget || !m_frameSource) return;

//     const qint64 latest = m_frameSource->latestFrameIndex();
//     if (latest < 0) return;

//     const int windowSize = qMax(1, m_lastXRange);
//     const qint64 viewStart = latest - windowSize + 1;
//     const qint64 readStart = qMax<qint64>(0, viewStart);
//     const QList<FrameRecord> frames = applyFilterToFrames(readWindowFrames(readStart, latest, true));
//     m_cscanWidget->setRealtimeWindow(frames, viewStart, latest);
// }

//============================================================
void ViewStateController::refreshCScanWindowFromStore()
{
    if (!m_cscanWidget || !m_frameSource) return;

    const qint64 latest = m_frameSource->latestFrameIndex();
    if (latest < 0) return;

    const int windowSize = qMax(1, m_lastXRange);
    const qint64 viewStart = latest - windowSize + 1;
    const qint64 readStart = qMax<qint64>(0, viewStart);

    const QList<FrameRecord> rawFrames =
        readWindowFrames(readStart, latest, true);

    const QList<FrameRecord> displayFrames =
        applyFilterToFrames(rawFrames);

    m_cscanWidget->setRealtimeWindow(displayFrames, viewStart, latest);
}
//===============================================================================

bool ViewStateController::handleHistoryEvent(QObject *watched,
                                             QEvent *event,
                                             QWidget *plotViewport,
                                             QWidget *cscanWidget,
                                             bool running)
{
    Q_UNUSED(running);
    if (!plotViewport || !cscanWidget || !m_plotter || !m_frameSource) {
        return false;
    }

    const bool isHistoryView = (watched == plotViewport || watched == cscanWidget);
    if (!isHistoryView) return false;

    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() == Qt::LeftButton &&
            !(mouseEvent->modifiers() & Qt::ControlModifier)) {
            m_draggingHistory = true;
            m_dragSource = watched;
            m_lastDragPos = mouseEvent->pos();
            m_plotter->setFollowLatest(false);
            if (m_viewEndIndex < 0) m_viewEndIndex = m_frameSource->latestFrameIndex();
            return true;
        }
    } else if (event->type() == QEvent::MouseMove && m_draggingHistory && watched == m_dragSource) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        int deltaX = mouseEvent->pos().x() - m_lastDragPos.x();
        m_lastDragPos = mouseEvent->pos();

        QWidget *sourceWidget = (watched == plotViewport) ? plotViewport : cscanWidget;
        int widgetWidth = qMax(1, sourceWidget->width());
        if (auto *signalPlot = qobject_cast<SignalPlotWidget *>(sourceWidget)) {
            widgetWidth = qMax(1, signalPlot->plotRect().width());
        }
        m_pendingDeltaX += deltaX;
        m_pendingWidgetWidth = widgetWidth;
        if (!m_dragThrottleTimer->isActive()) {
            m_dragThrottleTimer->start();
        }
        return true;
    } else if (event->type() == QEvent::MouseButtonRelease && m_draggingHistory && watched == m_dragSource) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
            if (m_pendingDeltaX != 0) {
                shiftHistoryByPixels(m_pendingDeltaX, m_pendingWidgetWidth);
                m_pendingDeltaX = 0;
            }
            m_dragThrottleTimer->stop();
            m_draggingHistory = false;
            m_dragSource = nullptr;
            return true;
        }
    }

    return false;
}

void ViewStateController::shiftHistoryByPixels(int deltaX, int widgetWidth)
{
    if (widgetWidth <= 0 || !m_frameSource) return;

    const qint64 latest = m_frameSource->latestFrameIndex();
    if (latest < 0) return;

    const int windowSize = qMax(1, m_lastXRange);
    const double samplesPerPixel = double(windowSize) / double(widgetWidth);
    const qint64 shift = qRound64(-double(deltaX) * samplesPerPixel);
    if (shift == 0) return;

    if (m_viewEndIndex < 0) m_viewEndIndex = latest;
    const qint64 minEnd = qMin<qint64>(latest, windowSize - 1);
    m_viewEndIndex = qBound<qint64>(minEnd, m_viewEndIndex + shift, latest);
    refreshHistoryWindow(false);
}
