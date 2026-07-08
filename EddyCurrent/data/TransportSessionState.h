#ifndef TRANSPORTSESSIONSTATE_H
#define TRANSPORTSESSIONSTATE_H

#include <QObject>
#include <QString>

#include "TransportTypes.h"

class TransportSessionState : public QObject
{
    Q_OBJECT

public:
    explicit TransportSessionState(QObject *parent = nullptr);

    const TransportConfig &config() const;
    void setConfig(const TransportConfig &config);

    bool isRunning() const;
    void setRunning(bool running);

    bool isClientConnected() const;
    void setClientConnected(bool clientConnected);

    bool hasReceivedData() const;
    void setHasReceivedData(bool hasReceivedData);

    qint64 latestFrameIndex() const;
    void setLatestFrameIndex(qint64 latestFrameIndex);

    int latestChannelCount() const;
    void setLatestChannelCount(int latestChannelCount);

    QString statusText() const;
    void setStatusText(const QString &statusText);

    QString lastError() const;
    void setLastError(const QString &lastError);

    void resetRuntimeState();

signals:
    void configChanged();
    void runtimeChanged();
    void statusTextChanged();
    void lastErrorChanged();

private:
    TransportConfig m_config;
    bool m_running = false;
    bool m_clientConnected = false;
    bool m_hasReceivedData = false;
    qint64 m_latestFrameIndex = -1;
    int m_latestChannelCount = 0;
    QString m_statusText;
    QString m_lastError;
};

#endif // TRANSPORTSESSIONSTATE_H
