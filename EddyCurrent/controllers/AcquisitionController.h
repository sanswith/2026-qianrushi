// AcquisitionController.h
#ifndef ACQUISITIONCONTROLLER_H
#define ACQUISITIONCONTROLLER_H

#include <QList>
#include <QObject>

#include "ConnectionConfig.h"
#include "SignalFilterProcessor.h"

class ChannelModel;
class CScanWidget;
class RealTimePlotter;
class SerialController;
class SessionDataStore;
class ViewStateController;

// Manages the full acquisition lifecycle: serial start/stop, session preparation,
// history restore, and per-frame data routing.
//
// All collaborators are injected via setDependencies(); this class does NOT own
// any of them (ownership remains with MainWindow).
class AcquisitionController : public QObject
{
    Q_OBJECT
public:
    explicit AcquisitionController(QObject *parent = nullptr);

    void setDependencies(SerialController    *serial,
                         SessionDataStore    *store,
                         ViewStateController *viewState,
                         RealTimePlotter     *plotter,
                         CScanWidget         *cscan,
                         ChannelModel        *channelModel);

    bool isRunning() const;
    void setFilterEnabled(bool enabled);
    bool isFilterEnabled() const;
    void setFilterCutoff(double cutoffFrequency);
    double filterCutoff() const;
    void resetFilter();
    SignalFilterProcessor &filterProcessor() { return m_filterProcessor; }

    // Called when the user clicks the start/stop button.
    void toggleAcquisition(const ConnectionConfig &config);

    // Feed a parsed frame from SerialController into the store + display.
    // Returns the assigned frame index.
    qint64 onFrameReceived(const QList<double> &values);

signals:
    void acquisitionStarted();
    void acquisitionStopped();
    // True if prior session history was found and restored; false if we started fresh.
    void sessionRestored(bool hasHistory);
    void errorOccurred(const QString &message);
    // Emitted every frame; carries the latest frame index and channel count.
    void frameIndexUpdated(qint64 frameIndex, int channelCount);
    void dualDataReady(qint64 frameIndex, const QList<double> &rawValues, const QList<double> &filteredValues, bool filterEnabled);

private:
    void startAcquisition(const ConnectionConfig &config);
    void stopAcquisition();
    void prepareEmptyCaptureView();
    bool restoreCaptureSessionView();

    SerialController    *m_serial       = nullptr;
    SessionDataStore    *m_store        = nullptr;
    ViewStateController *m_viewState    = nullptr;
    RealTimePlotter     *m_plotter      = nullptr;
    CScanWidget         *m_cscan        = nullptr;
    ChannelModel        *m_channelModel = nullptr;
    SignalFilterProcessor m_filterProcessor;
};

#endif // ACQUISITIONCONTROLLER_H
