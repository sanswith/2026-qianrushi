#ifndef VIEWSTATECONTROLLER_H
#define VIEWSTATECONTROLLER_H

#include <QList>
#include <QObject>
#include <QPoint>

struct FrameRecord;
class QEvent;
class QTimer;
class QWidget;
class QMouseEvent;
class IFrameSource;
class RealTimePlotter;
class CScanWidget;
class SignalFilterProcessor;

class ViewStateController : public QObject
{
    Q_OBJECT
public:
    explicit ViewStateController(QObject *parent = nullptr);

    // void setDependencies(RealTimePlotter *plotter, CScanWidget *cscanWidget, IFrameSource *source);

    void setDependencies(RealTimePlotter *plotter,
                         RealTimePlotter *patternPlotter,
                         CScanWidget *cscanWidget,
                         IFrameSource *source);
    void setFrameSource(IFrameSource *source);  //ben
    void setFilterProcessor(SignalFilterProcessor *processor);

    void setXRange(int xRange);
    int xRange() const;
    void setViewEndIndex(qint64 viewEndIndex);
    qint64 latestFrameIndex() const;
    bool currentViewRange(qint64 &startIndex, qint64 &endIndex) const;

    void refreshHistoryWindow(bool forceLatestEnd = false);
    void refreshPlotWindowFromStoreToLatest();
    void refreshCScanWindowFromStore();

    bool handleHistoryEvent(QObject *watched,
                            QEvent *event,
                            QWidget *plotViewport,
                            QWidget *cscanWidget,
                            bool running);

private:
    QList<FrameRecord> readWindowFrames(qint64 startIndex, qint64 endIndex, bool allowCache);
    QList<FrameRecord> applyFilterToFrames(const QList<FrameRecord> &frames);
    void shiftHistoryByPixels(int deltaX, int widgetWidth);

    RealTimePlotter *m_plotter = nullptr;
    CScanWidget *m_cscanWidget = nullptr;
    RealTimePlotter *m_patternPlotter = nullptr; // ben
    IFrameSource *m_frameSource = nullptr;
    SignalFilterProcessor *m_filterProcessor = nullptr;

    int m_lastXRange = 600;
    qint64 m_viewEndIndex = -1;
    bool m_draggingHistory = false;
    QPoint m_lastDragPos;
    QObject *m_dragSource = nullptr;

    QTimer *m_dragThrottleTimer = nullptr;
    int m_pendingDeltaX = 0;
    int m_pendingWidgetWidth = 0;
    IFrameSource *m_liveFrameSource = nullptr;
    IFrameSource *m_cachedFrameSource = nullptr;
    qint64 m_cachedReadStart = -1;
    qint64 m_cachedReadEnd = -1;
    qint64 m_cachedLatest = -1;
    QList<FrameRecord> m_cachedFrames;
    IFrameSource *m_lastAppliedSource = nullptr;
    qint64 m_lastAppliedStart = -1;
    qint64 m_lastAppliedEnd = -1;
    qint64 m_lastAppliedLatest = -1;
    static constexpr int kDragThrottleIntervalMs = 45;
};

#endif // VIEWSTATECONTROLLER_H
