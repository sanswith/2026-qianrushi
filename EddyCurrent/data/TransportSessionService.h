#ifndef TRANSPORTSESSIONSERVICE_H
#define TRANSPORTSESSIONSERVICE_H

#include <QObject>
#include <QString>
#include <QtGlobal>

struct TransportConfig;
class TransportSessionState;

class TransportSessionService : public QObject
{
    Q_OBJECT

public:
    explicit TransportSessionService(QObject *parent = nullptr);

    TransportSessionState *state() const;

    void setConfig(const TransportConfig &config);
    void markAcquisitionStarted();
    void markAcquisitionStopped();
    void markTransportConnected(bool connected);
    void markDataReceived();
    void markFrameUpdated(qint64 frameIndex, int channelCount);
    void markSessionRestored(bool hasHistory);
    void setTransportError(const QString &message);
    void setAcquisitionError(const QString &message);
    void clearError();

private:
    QString waitingForDataStatus() const;
    QString restoredStatus(bool hasHistory) const;
    QString disconnectedStatus() const;
    QString receivingStatus(qint64 frameIndex, int channelCount) const;

    TransportSessionState *m_state = nullptr;
};

#endif // TRANSPORTSESSIONSERVICE_H
