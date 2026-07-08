// RealTimePlotter.cpp
#include "RealTimePlotter.h"

#include "FrameRecord.h"
#include "AppStyle.h"
#include "SignalPlotWidget.h"

#include <algorithm>
#include <limits>
#include <QDebug>
#include <QPen>
#include <QTimer>
#include <QtMath>

namespace {
constexpr qint64 kInvalidSyncedKey = std::numeric_limits<qint64>::min();

bool nearlyEqual(double lhs, double rhs)
{
    return qAbs(lhs - rhs) <= 1e-9;
}
}

RealTimePlotter::RealTimePlotter(SignalPlotWidget *view, int maxPoints, int channelCount, QObject *parent)
    : QObject(parent), m_chart(view), m_maxPoints(maxPoints)
{
    if (!m_chart) {
        return;
    }

    m_chart->legend->setVisible(false);
    m_chart->setAutoAddPlottableToLegend(false);
    m_chart->axisRect()->setBackground(Qt::NoBrush);
    m_chart->axisRect()->setupFullAxesBox(false);
    // Prefer software rendering for clearer lines/text on most desktop setups.
    m_chart->setOpenGl(false);

    m_axisX = m_chart->xAxis;
    m_axisY = m_chart->yAxis2;

    m_chart->xAxis2->setVisible(false);
    m_chart->yAxis->setVisible(false);
    m_axisX->setRange(-(m_maxPoints - 1), 0);
    m_axisX->setNumberFormat("f");
    m_axisX->setNumberPrecision(0);
    m_axisX->setSubTicks(false);

    m_axisY->setVisible(true);
    m_axisY->setRange(-10, 100);
    m_axisY->setNumberFormat("gb");
    m_axisY->setNumberPrecision(6);
    m_axisY->setSubTicks(false);

    QSharedPointer<QCPAxisTicker> xTicker(new QCPAxisTicker);
    xTicker->setTickCount(7);
    m_axisX->setTicker(xTicker);

    QSharedPointer<QCPAxisTicker> yTicker(new QCPAxisTicker);
    yTicker->setTickCount(6);
    m_axisY->setTicker(yTicker);

    applyRenderPerformanceMode();
    applyTheme();

    // 根据参数预创建初始通道（可为 0，后续动态扩展）
    ensureChannelCount(channelCount);

    m_refreshTimer = new QTimer(this);
    connect(m_refreshTimer, &QTimer::timeout, this, &RealTimePlotter::updateUI);
    updateRefreshPolicy();
}

void RealTimePlotter::applyTheme()
{
    const auto p = AppStyle::palette();
    if (m_chart) {
        m_chart->setBackground(Qt::NoBrush);
        m_chart->axisRect()->setBackground(QBrush(p.chartPlotBg));
    }

    const QPen axisPen(p.chartAxis);
    const QPen tickPen(p.chartAxis);
    const QPen subTickPen(p.chartAxis);
    const QPen gridPen(p.chartGrid);
    const QPen zeroPen(p.chartGrid);

    if (m_axisX) {
        m_axisX->setBasePen(axisPen);
        m_axisX->setTickPen(tickPen);
        m_axisX->setSubTickPen(subTickPen);
        m_axisX->setTickLabelColor(p.chartLabel);
        m_axisX->setLabelColor(p.chartLabel);
        m_axisX->grid()->setPen(gridPen);
        m_axisX->grid()->setSubGridVisible(false);
        m_axisX->grid()->setZeroLinePen(zeroPen);
    }
    if (m_axisY) {
        m_axisY->setBasePen(axisPen);
        m_axisY->setTickPen(tickPen);
        m_axisY->setSubTickPen(subTickPen);
        m_axisY->setTickLabelColor(p.chartLabel);
        m_axisY->setLabelColor(p.chartLabel);
        m_axisY->grid()->setPen(gridPen);
        m_axisY->grid()->setSubGridVisible(false);
        m_axisY->grid()->setZeroLinePen(zeroPen);
    }

    for (int i = 0; i < m_seriesList.size(); ++i) {
        if (!m_seriesList[i]) {
            continue;
        }
        QPen pen = m_seriesList[i]->pen();
        pen.setWidthF(m_curveLineWidth);
        m_seriesList[i]->setPen(pen);
    }

    if (m_chart) {
        m_chart->replot(QCustomPlot::rpQueuedReplot);
    }
}

void RealTimePlotter::addData(const QList<double> &values, qint64 frameIndex) {
    if (frameIndex >= 0) {
        m_timestamp = frameIndex;
    }
    ensureChannelCount(values.size());
    int count = qMin(values.size(), (int)m_seriesList.size());

    for (int i = 0; i < count; ++i) {
        QVector<QPointF> &buffer = m_dataBuffers[i];
        buffer.append(QPointF(m_timestamp, values[i]));
        trimBuffer(buffer);
        m_channelDirty[i] = true;
    }
    m_dataDirty = true;
    if (m_followLatest) {
        m_axisDirty = true;
    }
    m_timestamp++;
}

void RealTimePlotter::createNewSeries(int index) {
    if (!m_chart) {
        return;
    }

    QCPGraph *series = m_chart->addGraph(m_axisX, m_axisY);

    QColor color;
    color.setHsv((index * 41) % 360, 150, 210);
    QPen pen(color);
    pen.setWidthF(m_curveLineWidth);
    series->setPen(pen);
    series->setLineStyle(QCPGraph::lsLine);
    series->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone));
    series->setAdaptiveSampling(true);
    series->setAntialiased(true);

    m_seriesList.append(series);
    m_channelDirty.append(true);
    m_lastSyncedKeys.append(kInvalidSyncedKey);
    QVector<QPointF> buffer;
    buffer.reserve(realtimeBufferLimit());
    m_dataBuffers.append(buffer);
    QVector<double> keys;
    keys.reserve(realtimeBufferLimit());
    m_keyBuffers.append(keys);
    QVector<double> values;
    values.reserve(realtimeBufferLimit());
    m_valueBuffers.append(values);
    updateRefreshPolicy();
    applyRenderPerformanceMode();
}

void RealTimePlotter::ensureChannelCount(int channelCount) {
    if (channelCount <= m_seriesList.size()) return;
    for (int i = m_seriesList.size(); i < channelCount; ++i) {
        createNewSeries(i);
    }
}

void RealTimePlotter::setChannelVisible(int index, bool visible) {
    if (index < 0 || index >= m_seriesList.size()) return;
    if (m_seriesList[index]->visible() == visible) return;
    m_seriesList[index]->setVisible(visible);
    if (visible) {
        syncSeriesData(index, true);
    }
    if (m_chart) {
        m_chart->replot(QCustomPlot::rpQueuedReplot);
    }
}

int RealTimePlotter::channelCount() const {
    return m_seriesList.size();
}

QColor RealTimePlotter::channelColor(int index) const {
    if (index < 0 || index >= m_seriesList.size()) return QColor("#64748b");
    return m_seriesList[index]->pen().color();
}

void RealTimePlotter::setFollowLatest(bool follow)
{
    m_followLatest = follow;
}

bool RealTimePlotter::isFollowingLatest() const
{
    return m_followLatest;
}

void RealTimePlotter::setViewRange(qint64 startIndex, qint64 endIndex)
{
    if (startIndex > endIndex) return;
    m_followLatest = false;
    m_viewStartIndex = startIndex;
    m_viewEndIndex = endIndex;
    syncAxisRanges();
    m_axisDirty = false;
    if (m_chart) {
        m_chart->replot(QCustomPlot::rpQueuedReplot);
    }
}

void RealTimePlotter::setHistoryWindow(const QList<FrameRecord> &frames, qint64 viewStartIndex, qint64 viewEndIndex)
{
    int maxChannels = 0;
    for (const FrameRecord &frame : frames) {
        maxChannels = qMax(maxChannels, frame.values.size());
    }
    ensureChannelCount(maxChannels);

    for (int i = 0; i < m_dataBuffers.size(); ++i) {
        m_dataBuffers[i].clear();
        m_dataBuffers[i].reserve(frames.size());
    }

    for (const FrameRecord &frame : frames) {
        for (int ch = 0; ch < frame.values.size() && ch < m_dataBuffers.size(); ++ch) {
            m_dataBuffers[ch].append(QPointF(frame.index, frame.values[ch]));
        }
    }

    for (int i = 0; i < m_channelDirty.size(); ++i) {
        m_channelDirty[i] = true;
    }
    for (int i = 0; i < m_lastSyncedKeys.size(); ++i) {
        m_lastSyncedKeys[i] = kInvalidSyncedKey;
    }

    const QCP::AntialiasedElements oldAA = m_chart ? m_chart->antialiasedElements() : QCP::aeNone;
    const QCP::AntialiasedElements oldNotAA = m_chart ? m_chart->notAntialiasedElements() : QCP::aeNone;
    if (m_chart) {
        m_chart->setAntialiasedElements(QCP::aeNone);
        m_chart->setNotAntialiasedElements(QCP::aeAll);
    }

    syncVisibleSeriesData();

    m_dataDirty = false;
    m_axisDirty = false;

    if (viewStartIndex <= viewEndIndex) {
        m_followLatest = false;
        m_viewStartIndex = viewStartIndex;
        m_viewEndIndex = viewEndIndex;
        syncAxisRanges();
    }

    if (m_chart) {
        m_chart->replot(QCustomPlot::rpImmediateRefresh);
        m_chart->setAntialiasedElements(oldAA);
        m_chart->setNotAntialiasedElements(oldNotAA);
    }
}

qint64 RealTimePlotter::currentTimestamp() const
{
    return m_timestamp;
}

int RealTimePlotter::maxPoints() const
{
    return m_maxPoints;
}

void RealTimePlotter::resyncLatestView()
{
    if (!m_chart) {
        return;
    }

    m_followLatest = true;
    m_dataDirty = true;
    m_axisDirty = true;
    updateUI();
}

bool RealTimePlotter::currentWindowValueRange(double &minValue, double &maxValue) const
{
    if (m_seriesList.isEmpty() || m_dataBuffers.isEmpty()) {
        return false;
    }

    const qint64 windowEnd = m_followLatest ? (m_timestamp - 1) : m_viewEndIndex;
    const qint64 windowStart = m_followLatest ? (windowEnd - m_maxPoints + 1) : m_viewStartIndex;

    bool hasValue = false;
    double localMin = 0.0;
    double localMax = 0.0;

    for (int i = 0; i < m_dataBuffers.size() && i < m_seriesList.size(); ++i) {
        if (!m_seriesList[i] || !m_seriesList[i]->visible()) {
            continue;
        }

        const QVector<QPointF> &buffer = m_dataBuffers[i];
        for (const QPointF &point : buffer) {
            if (point.x() < windowStart || point.x() > windowEnd) {
                continue;
            }

            if (!hasValue) {
                localMin = point.y();
                localMax = point.y();
                hasValue = true;
            } else {
                localMin = qMin(localMin, point.y());
                localMax = qMax(localMax, point.y());
            }
        }
    }

    if (!hasValue) {
        return false;
    }

    minValue = localMin;
    maxValue = localMax;
    return true;
}

bool RealTimePlotter::currentYRange(double &minValue, double &maxValue) const
{
    if (!m_axisY) {
        return false;
    }

    const QCPRange range = m_axisY->range();
    minValue = range.lower;
    maxValue = range.upper;
    return true;
}

void RealTimePlotter::updateUI() {
    if (m_seriesList.isEmpty() || !m_chart) return;

    if (!m_dataDirty && !m_axisDirty) {
        return;
    }

    if (m_dataDirty) {
        syncVisibleSeriesData();
    }

    if (m_axisDirty) {
        syncAxisRanges();
    }

    m_dataDirty = false;
    m_axisDirty = false;
    m_chart->replot(QCustomPlot::rpQueuedReplot);
}

void RealTimePlotter::setXRange(int range) {
    if (range <= 0) return;
    m_maxPoints = range;

    for (QVector<QPointF> &buffer : m_dataBuffers) {
        trimBuffer(buffer);
        buffer.squeeze();
        buffer.reserve(realtimeBufferLimit());
    }

    if (m_followLatest) {
        m_axisDirty = true;
    } else {
        m_viewStartIndex = m_viewEndIndex - m_maxPoints + 1;
        m_axisDirty = true;
    }

    m_dataDirty = true;
    updateRefreshPolicy();
    applyRenderPerformanceMode();
}

void RealTimePlotter::setYRange(double min, double max) {
    if (min >= max) return; // 简单的防错逻辑
    if (m_axisY) {
        const QCPRange currentRange = m_axisY->range();
        if (nearlyEqual(currentRange.lower, min) &&
            nearlyEqual(currentRange.upper, max)) {
            return;
        }
    }
    if (m_axisY) {
        m_axisY->setRange(min, max);
    }
    emit yRangeChanged(min, max);
    if (m_chart) {
        m_chart->replot(QCustomPlot::rpQueuedReplot);
    }
}

void RealTimePlotter::reset() {
    m_timestamp = 0; // 时间戳归零
    m_followLatest = true;
    for (int i = 0; i < m_dataBuffers.size(); ++i) {
        m_dataBuffers[i].clear();
        m_keyBuffers[i].clear();
        m_valueBuffers[i].clear();
        if (i < m_lastSyncedKeys.size()) {
            m_lastSyncedKeys[i] = kInvalidSyncedKey;
        }
        if (m_seriesList[i]) {
            m_seriesList[i]->data()->clear();
        }
    }
    for (int i = 0; i < m_channelDirty.size(); ++i) {
        m_channelDirty[i] = false;
    }
    if (m_axisX) {
        m_axisX->setRange(-(m_maxPoints - 1), 0); // 坐标轴复位（右侧开始长数据）
    }
    m_dataDirty = false;
    m_axisDirty = false;
    if (m_chart) {
        m_chart->replot(QCustomPlot::rpQueuedReplot);
    }
}

int RealTimePlotter::realtimeBufferLimit() const
{
    const int padding = qMax(200, m_maxPoints / 5);
    return qMax(1000, m_maxPoints + padding);
}

void RealTimePlotter::trimBuffer(QVector<QPointF> &buffer)
{
    const int limit = realtimeBufferLimit();
    if (buffer.size() <= limit) {
        return;
    }

    const int overflow = buffer.size() - limit;
    buffer.remove(0, overflow);
}

void RealTimePlotter::setCurveLineWidth(qreal width)
{
    if (width <= 0) return;
    m_curveLineWidth = width;
    for (QCPGraph *series : m_seriesList) {
        QPen pen = series->pen();
        pen.setWidthF(width);
        series->setPen(pen);
    }
    updateRefreshPolicy();
    applyRenderPerformanceMode();
    if (m_chart) {
        m_chart->replot(QCustomPlot::rpQueuedReplot);
    }
}

qreal RealTimePlotter::curveLineWidth() const
{
    return m_curveLineWidth;
}

void RealTimePlotter::setHighQualityRenderingPreferred(bool preferred)
{
    if (m_highQualityRenderingPreferred == preferred) {
        return;
    }
    m_highQualityRenderingPreferred = preferred;
    applyRenderPerformanceMode();
    if (m_chart) {
        m_chart->replot(QCustomPlot::rpQueuedReplot);
    }
}

bool RealTimePlotter::highQualityRenderingPreferred() const
{
    return m_highQualityRenderingPreferred;
}

void RealTimePlotter::syncAxisRanges()
{
    if (!m_axisX) {
        return;
    }

    if (m_followLatest) {
        const qint64 endTime = m_timestamp - 1;
        const qint64 startTime = endTime - m_maxPoints + 1;
        m_axisX->setRange(startTime, endTime);
    } else {
        m_axisX->setRange(m_viewStartIndex, m_viewEndIndex);
    }
}

void RealTimePlotter::syncVisibleSeriesData()
{
    for (int i = 0; i < m_seriesList.size() && i < m_dataBuffers.size(); ++i) {
        QCPGraph *graph = m_seriesList[i];
        if (!graph || !graph->visible()) {
            continue;
        }
        if (i < m_channelDirty.size() && !m_channelDirty[i]) {
            continue;
        }
        syncSeriesData(i, !m_followLatest);
        if (i < m_channelDirty.size()) {
            m_channelDirty[i] = false;
        }
    }
}

void RealTimePlotter::syncSeriesData(int index, bool forceFullResync)
{
    if (index < 0 ||
        index >= m_seriesList.size() ||
        index >= m_dataBuffers.size() ||
        index >= m_keyBuffers.size() ||
        index >= m_valueBuffers.size() ||
        index >= m_lastSyncedKeys.size()) {
        return;
    }

    QCPGraph *graph = m_seriesList[index];
    if (!graph) {
        return;
    }

    const QVector<QPointF> &buffer = m_dataBuffers[index];
    QVector<double> &keys = m_keyBuffers[index];
    QVector<double> &values = m_valueBuffers[index];
    if (buffer.isEmpty()) {
        graph->data()->clear();
        m_lastSyncedKeys[index] = kInvalidSyncedKey;
        return;
    }

    const double firstKey = buffer.first().x();
    const double lastKey = buffer.last().x();
    const qint64 lastSyncedKey = m_lastSyncedKeys[index];
    const bool graphNeedsReset = graph->data()->isEmpty()
        || forceFullResync
        || lastSyncedKey == kInvalidSyncedKey
        || lastSyncedKey < firstKey - 1.0
        || lastSyncedKey > lastKey;

    if (graphNeedsReset) {
        keys.resize(buffer.size());
        values.resize(buffer.size());
        for (int i = 0; i < buffer.size(); ++i) {
            keys[i] = buffer[i].x();
            values[i] = buffer[i].y();
        }
        graph->setData(keys, values, true);
        m_lastSyncedKeys[index] = qint64(lastKey);
        return;
    }

    const auto firstUnsyncedIt = std::upper_bound(
        buffer.cbegin(),
        buffer.cend(),
        double(lastSyncedKey),
        [](double key, const QPointF &point) { return key < point.x(); });

    const int appendCount = int(buffer.cend() - firstUnsyncedIt);
    if (appendCount > 0) {
        keys.resize(appendCount);
        values.resize(appendCount);
        for (int i = 0; i < appendCount; ++i) {
            const QPointF &point = firstUnsyncedIt[i];
            keys[i] = point.x();
            values[i] = point.y();
        }
        graph->addData(keys, values, true);
    }

    graph->data()->removeBefore(firstKey);
    graph->data()->removeAfter(lastKey);
    m_lastSyncedKeys[index] = qint64(lastKey);
}

void RealTimePlotter::updateRefreshPolicy()
{
    if (!m_refreshTimer) {
        return;
    }
    m_refreshTimer->start(targetRefreshIntervalMs());
}

bool RealTimePlotter::usePerformanceRenderMode() const
{
    const int visiblePointBudget = qMax(1, m_seriesList.size()) * qMax(1, m_maxPoints);
    return m_curveLineWidth >= 1.3 || visiblePointBudget >= 5000;
}

int RealTimePlotter::targetRefreshIntervalMs() const
{
    if (m_userRefreshRateFps > 0) {
        return qBound(16, 1000 / m_userRefreshRateFps, 200);
    }
    const int visiblePointBudget = qMax(1, m_seriesList.size()) * qMax(1, m_maxPoints);
    if (m_curveLineWidth >= 2.4 || visiblePointBudget >= 16000) {
        return 100;
    }
    if (m_curveLineWidth >= 1.8 || visiblePointBudget >= 10000) {
        return 80;
    }
    if (m_curveLineWidth >= 1.3 || visiblePointBudget >= 5000) {
        return 65;
    }
    return 50;
}

void RealTimePlotter::applyRenderPerformanceMode()
{
    if (!m_chart) {
        return;
    }

    const bool performanceMode = !m_highQualityRenderingPreferred || usePerformanceRenderMode();
    m_chart->setPlottingHint(QCP::phImmediateRefresh, false);
    m_chart->setPlottingHint(QCP::phFastPolylines, performanceMode);
    if (performanceMode) {
        m_chart->setAntialiasedElements(QCP::aeNone);
        m_chart->setNotAntialiasedElements(QCP::aeAll);
    } else {
        m_chart->setAntialiasedElements(QCP::aePlottables | QCP::aeAxes | QCP::aeGrid);
        m_chart->setNotAntialiasedElements(QCP::aeNone);
    }
    m_renderingForPerformance = performanceMode;
}

void RealTimePlotter::setRefreshRate(int fps)
{
    m_userRefreshRateFps = (fps > 0) ? fps : 0;
    updateRefreshPolicy();
}

int RealTimePlotter::refreshRate() const
{
    return m_userRefreshRateFps;
}
