#ifndef CSCANWIDGET_H
#define CSCANWIDGET_H

#include "qcustomplot/qcustomplot.h"
#include "FrameRecord.h"
#include <QWidget>

class QTimer;

class CScanWidget : public QCustomPlot
{
    Q_OBJECT
public:
    explicit CScanWidget(QWidget *parent = nullptr);

    void addData(const QList<double> &channelValues);
    void setTimeWindow(int points);
    void setValueRange(double min, double max);
    void setPlotMargins(int left, int top, int right, int bottom);
    void reset();
    void applyTheme();
    void setHistoryWindow(const QList<FrameRecord> &frames, qint64 viewStartIndex, qint64 viewEndIndex);
    void setRealtimeWindow(const QList<FrameRecord> &frames, qint64 viewStartIndex, qint64 viewEndIndex);
    void clearData();
    void initializeWithValue(double value, int channelCount = 0);
    void addFrame(qint64 frameIndex, const QList<double> &channelValues);
    void showLatestRealtimeWindow();
    void syncXAxisRange(double min, double max);

signals:
    void plotMarginsChanged();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void setupColorMap();
    void rebuildColorGradient();
    void applyColorRange(double lower, double upper);
    void applyFallbackColorRange();
    int actualChannelCountForFrames(const QList<FrameRecord> &frames) const;
    int actualChannelCountForRange(const QList<FrameRecord> &frames,
                                   qint64 viewStartIndex,
                                   qint64 viewEndIndex) const;
    void ensureColorMapSize(int channelCount);
    void renderFrames(const QList<FrameRecord> &frames,
                      qint64 viewStartIndex,
                      qint64 viewEndIndex,
                      bool updateLiveBuffer);
    void renderLiveWindow();
    void trimLiveBuffer();
    int liveBufferLimit() const;

    QCPColorMap *m_colorMap = nullptr;
    QCPColorScale *m_colorScale = nullptr;

    int m_timeWindow = 500;
    int m_totalFrames = 0;
    int m_channelCount = 0;
    int m_lastKnownChannelCount = 0;
    double m_valueMin = 0.0;
    double m_valueMax = 100.0;
    bool m_autoValueRange = true;
    qint64 m_displayStartIndex = 0;
    qint64 m_displayEndIndex = -1;

    void doReplot();

    QList<FrameRecord> m_liveFrames;
    QTimer *m_refreshTimer = nullptr;
    bool m_historyMode = false;
    bool m_dataDirty = false;
    bool m_liveBufferDirty = false;
};

#endif // CSCANWIDGET_H
