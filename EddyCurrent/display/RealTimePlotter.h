// RealTimePlotter.h
#ifndef REALTIMEPLOTTER_H
#define REALTIMEPLOTTER_H

#include <QObject>
#include "FrameRecord.h"

class QCPAxis;
class QCPGraph;
class QTimer;
class SignalPlotWidget;

class RealTimePlotter : public QObject {
    Q_OBJECT
public:
    explicit RealTimePlotter(SignalPlotWidget *view, int maxPoints = 600, int channelCount = 0, QObject *parent = nullptr);
    // 修改 X 轴显示范围（滑动窗口大小）
    void setXRange(int range);
    // 修改 Y 轴显示范围
    void setYRange(double min, double max);
    void reset();
    void ensureChannelCount(int channelCount);
    void setChannelVisible(int index, bool visible);
    int channelCount() const;
    QColor channelColor(int index) const;
    void setFollowLatest(bool follow);
    bool isFollowingLatest() const;
    void applyTheme();
    void setViewRange(qint64 startIndex, qint64 endIndex);
    void setHistoryWindow(const QList<FrameRecord> &frames, qint64 viewStartIndex, qint64 viewEndIndex);
    qint64 currentTimestamp() const;
    int maxPoints() const;
    void resyncLatestView();
    bool currentWindowValueRange(double &minValue, double &maxValue) const;
    bool currentYRange(double &minValue, double &maxValue) const;
    void setCurveLineWidth(qreal width);
    qreal curveLineWidth() const;
    void setHighQualityRenderingPreferred(bool preferred);
    bool highQualityRenderingPreferred() const;
    void setRefreshRate(int fps);
    int refreshRate() const;

signals:
    void yRangeChanged(double minValue, double maxValue);

public slots:
    void addData(const QList<double> &values, qint64 frameIndex = -1); // 接收数据并存入缓冲

private slots:
    void updateUI(); // 定时刷新

private:
    void createNewSeries(int index);
    void syncAxisRanges();
    void syncVisibleSeriesData();
    void syncSeriesData(int index, bool forceFullResync = false);
    int realtimeBufferLimit() const;
    void trimBuffer(QVector<QPointF> &buffer);
    void updateRefreshPolicy();
    bool usePerformanceRenderMode() const;
    int targetRefreshIntervalMs() const;
    void applyRenderPerformanceMode();

    SignalPlotWidget *m_chart = nullptr;
    QCPAxis *m_axisX = nullptr;
    QCPAxis *m_axisY = nullptr;
    QList<QCPGraph*> m_seriesList;
    QList<QVector<QPointF>> m_dataBuffers;
    QList<QVector<double>> m_keyBuffers;
    QList<QVector<double>> m_valueBuffers;
    QList<qint64> m_lastSyncedKeys;
    QList<bool> m_channelDirty;
    QTimer *m_refreshTimer = nullptr;
    qint64 m_timestamp = 0;
    int m_maxPoints;
    bool m_followLatest = true;
    qreal m_curveLineWidth = 1.056;
    qint64 m_viewStartIndex = 0;
    qint64 m_viewEndIndex = 0;
    bool m_dataDirty = false;
    bool m_axisDirty = false;
    bool m_renderingForPerformance = false;
    bool m_highQualityRenderingPreferred = true;
    int m_userRefreshRateFps = 0;
};

#endif
