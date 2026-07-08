#include "CScanWidget.h"

#include "AppStyle.h"

#include <QResizeEvent>
#include <QTimer>

namespace {
constexpr int kDefaultTimeWindow = 500;
constexpr int kDefaultChannelCount = 32;
constexpr double kDefaultMin = 0.0;
constexpr double kDefaultMax = 100.0;
constexpr int kGradientLevelCount = 1024;
constexpr int kColorScaleBarWidth = 20;
}

CScanWidget::CScanWidget(QWidget *parent)
    : QCustomPlot(parent)
{
    setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    axisRect()->setRangeDrag(Qt::Horizontal);
    axisRect()->setRangeZoom(Qt::Horizontal);

    xAxis->setRange(-(m_timeWindow - 1), 0);
    yAxis->setRange(0, kDefaultChannelCount);
    yAxis->setRangeReversed(true);

    xAxis->setNumberFormat("f");
    xAxis->setNumberPrecision(0);
    xAxis->setSubTicks(false);
    xAxis->setTicks(false);
    xAxis->setTickLabels(false);
    yAxis->setNumberFormat("f");
    yAxis->setNumberPrecision(0);
    yAxis->setSubTicks(false);
    yAxis->setTicks(false);
    yAxis->setTickLabels(false);

    QSharedPointer<QCPAxisTicker> xTicker(new QCPAxisTicker);
    xTicker->setTickCount(6);
    xAxis->setTicker(xTicker);

    QSharedPointer<QCPAxisTicker> yTicker(new QCPAxisTicker);
    yTicker->setTickCount(5);
    yAxis->setTicker(yTicker);

    legend->setVisible(false);
    setAutoAddPlottableToLegend(false);

    setupColorMap();

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(50);
    connect(m_refreshTimer, &QTimer::timeout, this, &CScanWidget::doReplot);
    m_refreshTimer->start();

    applyTheme();
}

void CScanWidget::setupColorMap()
{
    m_colorMap = new QCPColorMap(xAxis, yAxis);
    m_colorMap->data()->setSize(m_timeWindow, kDefaultChannelCount);
    m_colorMap->data()->setRange(QCPRange(-(m_timeWindow - 1) - 0.5, 0.5),
                                 QCPRange(0, kDefaultChannelCount));
    m_channelCount = kDefaultChannelCount;

    m_colorScale = new QCPColorScale(this);
    m_colorScale->setType(QCPAxis::atRight);
    m_colorScale->setBarWidth(kColorScaleBarWidth);
    m_colorScale->setRangeDrag(false);
    m_colorScale->setRangeZoom(false);
    m_colorScale->setMinimumMargins(QMargins(8, 12, 12, 12));
    m_colorScale->setAutoMargins(QCP::msTop | QCP::msBottom | QCP::msRight);
    plotLayout()->addElement(0, 1, m_colorScale);

    m_colorScale->setDataRange(QCPRange(m_valueMin, m_valueMax));
    m_colorScale->axis()->setTickLabelColor(AppStyle::palette().chartLabel);

    m_colorMap->setColorScale(m_colorScale);

    rebuildColorGradient();

    m_colorMap->setInterpolate(true);

    rescaleAxes();
    replot();
}

void CScanWidget::rebuildColorGradient()
{
    QCPColorGradient gradient;
    gradient.setLevelCount(kGradientLevelCount);
    gradient.setColorInterpolation(QCPColorGradient::ciRGB);
    gradient.setPeriodic(false);
    gradient.setColorStopAt(0.00, QColor("#00007f"));
    gradient.setColorStopAt(0.12, QColor("#0000ff"));
    gradient.setColorStopAt(0.30, QColor("#00a8ff"));
    gradient.setColorStopAt(0.46, QColor("#00e5ff"));
    gradient.setColorStopAt(0.60, QColor("#7dff4d"));
    gradient.setColorStopAt(0.74, QColor("#f4ff00"));
    gradient.setColorStopAt(0.88, QColor("#ff9a00"));
    gradient.setColorStopAt(1.00, QColor("#d40000"));

    if (m_colorMap) {
        m_colorMap->setGradient(gradient);
    }
    if (m_colorScale) {
        m_colorScale->setGradient(gradient);
    }
}

void CScanWidget::applyColorRange(double lower, double upper)
{
    if (lower >= upper) {
        return;
    }

    if (m_colorScale) {
        m_colorScale->setDataRange(QCPRange(lower, upper));
    } else if (m_colorMap) {
        m_colorMap->setDataRange(QCPRange(lower, upper));
    }
}

void CScanWidget::applyFallbackColorRange()
{
    applyColorRange(m_valueMin, m_valueMax);
}

int CScanWidget::actualChannelCountForFrames(const QList<FrameRecord> &frames) const
{
    int maxChannels = 0;
    for (const FrameRecord &frame : frames) {
        maxChannels = qMax(maxChannels, frame.values.size());
    }
    return maxChannels;
}

int CScanWidget::actualChannelCountForRange(const QList<FrameRecord> &frames,
                                            qint64 viewStartIndex,
                                            qint64 viewEndIndex) const
{
    int maxChannels = 0;
    for (const FrameRecord &frame : frames) {
        if (frame.index < viewStartIndex || frame.index > viewEndIndex) {
            continue;
        }
        maxChannels = qMax(maxChannels, frame.values.size());
    }
    return maxChannels;
}

void CScanWidget::ensureColorMapSize(int channelCount)
{
    const int safeChannelCount = qMax(1, channelCount);
    if (safeChannelCount == m_channelCount &&
        m_colorMap &&
        m_colorMap->data() &&
        m_colorMap->data()->keySize() == m_timeWindow &&
        m_colorMap->data()->valueSize() == safeChannelCount) {
        return;
    }

    m_channelCount = safeChannelCount;
    if (channelCount > 0) {
        m_lastKnownChannelCount = channelCount;
    }
    if (m_colorMap && m_colorMap->data()) {
        m_colorMap->data()->setSize(m_timeWindow, m_channelCount);
        m_colorMap->data()->setRange(
            QCPRange(m_displayStartIndex - 0.5, m_displayEndIndex + 0.5),
            QCPRange(0, m_channelCount));
    }
    yAxis->setRange(0, m_channelCount);
}

void CScanWidget::renderFrames(const QList<FrameRecord> &frames,
                               qint64 viewStartIndex,
                               qint64 viewEndIndex,
                               bool updateLiveBuffer)
{
    if (!m_colorMap || !m_colorMap->data() || viewStartIndex > viewEndIndex) {
        return;
    }

    if (updateLiveBuffer) {
        m_liveFrames = frames;
        trimLiveBuffer();
    }

    const int actualChannelCount = actualChannelCountForRange(frames, viewStartIndex, viewEndIndex);
    ensureColorMapSize(actualChannelCount > 0 ? actualChannelCount : 1);

    m_displayStartIndex = viewStartIndex;
    m_displayEndIndex = viewEndIndex;

    applyFallbackColorRange();

    QCPColorMapData *data = m_colorMap->data();
    data->setRange(QCPRange(viewStartIndex - 0.5, viewEndIndex + 0.5),
                   QCPRange(0, qMax(1, m_channelCount)));
    data->fill(m_valueMin);

    for (const FrameRecord &frame : frames) {
        const qint64 col64 = frame.index - viewStartIndex;
        if (col64 < 0 || col64 >= m_timeWindow) {
            continue;
        }

        const int col = int(col64);
        for (int ch = 0; ch < frame.values.size() && ch < m_channelCount; ++ch) {
            data->setCell(col, ch, frame.values.at(ch));
        }
    }

    xAxis->setRange(viewStartIndex, viewEndIndex);
    yAxis->setRange(0, qMax(1, m_channelCount));
    m_totalFrames = frames.size();
}

void CScanWidget::renderLiveWindow()
{
    if (m_liveFrames.isEmpty()) {
        m_displayEndIndex = -1;
        m_displayStartIndex = -(m_timeWindow - 1);
        const int fallbackChannelCount = m_lastKnownChannelCount > 0 ? m_lastKnownChannelCount : kDefaultChannelCount;
        ensureColorMapSize(fallbackChannelCount);
        applyFallbackColorRange();
        if (m_colorMap && m_colorMap->data()) {
            m_colorMap->data()->setRange(QCPRange(m_displayStartIndex - 0.5, 0.5),
                                         QCPRange(0, qMax(1, m_channelCount)));
            m_colorMap->data()->fill(m_valueMin);
        }
        xAxis->setRange(m_displayStartIndex, 0);
        replot(QCustomPlot::rpQueuedReplot);
        return;
    }

    const qint64 latestIndex = m_liveFrames.last().index;
    const qint64 viewEndIndex = latestIndex;
    const qint64 viewStartIndex = viewEndIndex - m_timeWindow + 1;
    const int actualChannelCount = actualChannelCountForRange(
        m_liveFrames, viewStartIndex, viewEndIndex);
    ensureColorMapSize(actualChannelCount > 0 ? actualChannelCount : 1);
    renderFrames(m_liveFrames, viewStartIndex, viewEndIndex, false);
}

void CScanWidget::trimLiveBuffer()
{
    const int limit = liveBufferLimit();
    if (m_liveFrames.size() <= limit) {
        return;
    }

    m_liveFrames.erase(m_liveFrames.begin(), m_liveFrames.begin() + (m_liveFrames.size() - limit));
}

int CScanWidget::liveBufferLimit() const
{
    const int padding = qMax(200, m_timeWindow / 5);
    return qMax(1000, m_timeWindow + padding);
}

void CScanWidget::addData(const QList<double> &channelValues)
{
    const qint64 frameIndex = m_liveFrames.isEmpty() ? 0 : (m_liveFrames.last().index + 1);
    addFrame(frameIndex, channelValues);
}

void CScanWidget::doReplot()
{
    if (m_historyMode || !m_dataDirty) {
        return;
    }

    m_dataDirty = false;
    renderLiveWindow();
    replot(QCustomPlot::rpQueuedReplot);
}

void CScanWidget::setTimeWindow(int points)
{
    if (points <= 0 || points == m_timeWindow) {
        return;
    }

    m_timeWindow = points;
    if (m_historyMode && m_displayEndIndex >= m_displayStartIndex) {
        m_displayStartIndex = m_displayEndIndex - m_timeWindow + 1;
    } else if (m_liveFrames.isEmpty()) {
        m_displayStartIndex = -(m_timeWindow - 1);
        m_displayEndIndex = 0;
    }
    trimLiveBuffer();
    const int fallbackChannelCount = m_lastKnownChannelCount > 0
        ? m_lastKnownChannelCount
        : (m_channelCount > 0 ? m_channelCount : kDefaultChannelCount);
    ensureColorMapSize(fallbackChannelCount);

    if (!m_historyMode) {
        renderLiveWindow();
    } else if (m_colorMap && m_colorMap->data()) {
        m_colorMap->data()->setSize(m_timeWindow, qMax(1, m_channelCount));
        m_colorMap->data()->setRange(
            QCPRange(m_displayStartIndex - 0.5, m_displayEndIndex + 0.5),
            QCPRange(0, qMax(1, m_channelCount)));
    }

    replot(QCustomPlot::rpQueuedReplot);
}

void CScanWidget::setValueRange(double min, double max)
{
    if (min >= max) {
        return;
    }

    m_valueMin = min;
    m_valueMax = max;
    m_autoValueRange = false;

    applyFallbackColorRange();

    replot(QCustomPlot::rpQueuedReplot);
}

void CScanWidget::setPlotMargins(int left, int top, int right, int bottom)
{
    Q_UNUSED(top);
    Q_UNUSED(bottom);

    QCPAxisRect *ar = axisRect();
    if (!ar) {
        return;
    }

    const QMargins current = ar->margins();
    if (qAbs(current.left() - left) <= 1 && qAbs(current.right() - right) <= 1) {
        return;
    }

    ar->setMargins(QMargins(left, 0, right, 0));
    emit plotMarginsChanged();
}

void CScanWidget::reset()
{
    clearData();
}

void CScanWidget::applyTheme()
{
    const auto p = AppStyle::palette();

    setBackground(p.chartPlotBg);

    const QPen axisPen(p.chartAxis);
    const QPen tickPen(p.chartAxis);
    const QPen subTickPen(p.chartAxis);

    xAxis->setBasePen(axisPen);
    xAxis->setTickPen(tickPen);
    xAxis->setSubTickPen(subTickPen);
    xAxis->setTickLabelColor(p.chartLabel);
    xAxis->setLabelColor(p.chartLabel);

    yAxis->setBasePen(axisPen);
    yAxis->setTickPen(tickPen);
    yAxis->setSubTickPen(subTickPen);
    yAxis->setTickLabelColor(p.chartLabel);
    yAxis->setLabelColor(p.chartLabel);

    if (m_colorScale && m_colorScale->axis()) {
        QCPAxis *colorAxis = m_colorScale->axis();
        colorAxis->setBasePen(QPen(p.chartAxis));
        colorAxis->setTickPen(QPen(p.chartAxis));
        colorAxis->setSubTickPen(QPen(p.chartAxis));
        colorAxis->setTickLabelColor(p.chartLabel);
        colorAxis->setLabelColor(p.chartLabel);
        colorAxis->setPadding(10);
        colorAxis->setTickLabelPadding(6);
        colorAxis->setTickLength(0, 5);
        colorAxis->setSubTickLength(0, 2);
    }

    rebuildColorGradient();

    replot(QCustomPlot::rpQueuedReplot);
}

void CScanWidget::resizeEvent(QResizeEvent *event)
{
    QCustomPlot::resizeEvent(event);
    emit plotMarginsChanged();
}

void CScanWidget::setHistoryWindow(const QList<FrameRecord> &frames,
                                   qint64 viewStartIndex,
                                   qint64 viewEndIndex)
{
    m_historyMode = true;
    m_dataDirty = false;
    renderFrames(frames, viewStartIndex, viewEndIndex, false);
    replot(QCustomPlot::rpImmediateRefresh);
}

void CScanWidget::setRealtimeWindow(const QList<FrameRecord> &frames,
                                    qint64 viewStartIndex,
                                    qint64 viewEndIndex)
{
    m_historyMode = false;
    m_dataDirty = false;
    m_liveBufferDirty = false;
    renderFrames(frames, viewStartIndex, viewEndIndex, true);
    replot(QCustomPlot::rpImmediateRefresh);
}

void CScanWidget::clearData()
{
    m_totalFrames = 0;
    m_displayStartIndex = -(m_timeWindow - 1);
    m_displayEndIndex = 0;
    m_historyMode = false;
    m_dataDirty = false;
    m_liveBufferDirty = false;
    m_liveFrames.clear();

    const int fallbackChannelCount = m_lastKnownChannelCount > 0 ? m_lastKnownChannelCount : kDefaultChannelCount;
    ensureColorMapSize(fallbackChannelCount);
    applyFallbackColorRange();
    if (m_colorMap && m_colorMap->data()) {
        m_colorMap->data()->setRange(QCPRange(m_displayStartIndex - 0.5, 0.5),
                                     QCPRange(0, qMax(1, m_channelCount)));
        m_colorMap->data()->fill(m_valueMin);
    }
    xAxis->setRange(m_displayStartIndex, 0);

    replot(QCustomPlot::rpQueuedReplot);
}

void CScanWidget::initializeWithValue(double value, int channelCount)
{
    if (channelCount > 0) {
        ensureColorMapSize(channelCount);
    } else {
        const int fallbackChannelCount = m_lastKnownChannelCount > 0 ? m_lastKnownChannelCount : 1;
        ensureColorMapSize(fallbackChannelCount);
    }

    m_totalFrames = 0;
    m_displayStartIndex = -(m_timeWindow - 1);
    m_displayEndIndex = 0;
    m_historyMode = false;
    m_dataDirty = false;
    m_liveBufferDirty = false;
    m_liveFrames.clear();

    applyFallbackColorRange();
    if (m_colorMap && m_colorMap->data()) {
        m_colorMap->data()->setRange(QCPRange(m_displayStartIndex - 0.5, 0.5),
                                     QCPRange(0, qMax(1, m_channelCount)));
        m_colorMap->data()->fill(value);
    }
    xAxis->setRange(m_displayStartIndex, 0);

    replot(QCustomPlot::rpQueuedReplot);
}

void CScanWidget::addFrame(qint64 frameIndex, const QList<double> &channelValues)
{
    if (frameIndex < 0 || channelValues.isEmpty()) {
        return;
    }

    FrameRecord frame;
    frame.index = frameIndex;
    frame.values = channelValues;
    m_liveFrames.append(frame);
    trimLiveBuffer();

    const qint64 viewEndIndex = frameIndex;
    const qint64 viewStartIndex = viewEndIndex - m_timeWindow + 1;
    const int actualChannelCount = actualChannelCountForRange(
        m_liveFrames, viewStartIndex, viewEndIndex);
    ensureColorMapSize(actualChannelCount > 0 ? actualChannelCount : channelValues.size());

    m_totalFrames = m_liveFrames.size();
    m_liveBufferDirty = true;
    if (!m_historyMode) {
        m_dataDirty = true;
    }
}

void CScanWidget::showLatestRealtimeWindow()
{
    m_historyMode = false;
    m_dataDirty = false;
    renderLiveWindow();
    replot(QCustomPlot::rpImmediateRefresh);
}

void CScanWidget::syncXAxisRange(double min, double max)
{
    xAxis->setRange(min, max);
    replot(QCustomPlot::rpQueuedReplot);
}
