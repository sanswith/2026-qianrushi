#include "TransportSessionService.h"

#include "TransportSessionState.h"
#include "TransportTypes.h"

TransportSessionService::TransportSessionService(QObject *parent)
    : QObject(parent)
    , m_state(new TransportSessionState(this))
{
}

TransportSessionState *TransportSessionService::state() const
{
    return m_state;
}

void TransportSessionService::setConfig(const TransportConfig &config)
{
    if (!m_state) {
        return;
    }

    m_state->setConfig(config);
}

void TransportSessionService::markAcquisitionStarted()
{
    if (!m_state) {
        return;
    }

    m_state->setRunning(true);
    m_state->setClientConnected(m_state->config().isSerial());
    m_state->setHasReceivedData(false);
    m_state->setLatestFrameIndex(-1);
    m_state->setLatestChannelCount(0);
    m_state->setLastError(QString());
    m_state->setStatusText(waitingForDataStatus());
}

void TransportSessionService::markAcquisitionStopped()
{
    if (!m_state) {
        return;
    }

    m_state->setRunning(false);
    m_state->setClientConnected(false);
    m_state->setHasReceivedData(false);
    m_state->setStatusText(QStringLiteral("Acquisition stopped."));
}

void TransportSessionService::markTransportConnected(bool connected)
{
    if (!m_state) {
        return;
    }

    const bool changed = (m_state->isClientConnected() != connected);
    m_state->setClientConnected(connected);

    if (!m_state->isRunning()) {
        return;
    }

    if (!changed && connected) {
        return;
    }

    if (connected) {
        if (!m_state->hasReceivedData()) {
            m_state->setStatusText(waitingForDataStatus());
        }
        return;
    }

    if (m_state->config().isTcp()) {
        m_state->setStatusText(disconnectedStatus());
    }
}

void TransportSessionService::markDataReceived()
{
    if (!m_state) {
        return;
    }

    if (m_state->config().isTcp()) {
        m_state->setClientConnected(true);
    }
    m_state->setHasReceivedData(true);
}

void TransportSessionService::markFrameUpdated(qint64 frameIndex, int channelCount)
{
    if (!m_state) {
        return;
    }

    m_state->setHasReceivedData(true);
    m_state->setLatestFrameIndex(frameIndex);
    m_state->setLatestChannelCount(channelCount);
    m_state->setStatusText(receivingStatus(frameIndex, channelCount));
}

void TransportSessionService::markSessionRestored(bool hasHistory)
{
    if (!m_state) {
        return;
    }

    m_state->setStatusText(restoredStatus(hasHistory));
}

void TransportSessionService::setTransportError(const QString &message)
{
    if (!m_state) {
        return;
    }

    m_state->setLastError(message);
    m_state->setStatusText(message);
}

void TransportSessionService::setAcquisitionError(const QString &message)
{
    if (!m_state) {
        return;
    }

    m_state->setLastError(message);
    m_state->setStatusText(message);
}

void TransportSessionService::clearError()
{
    if (!m_state) {
        return;
    }

    if (m_state->lastError().isEmpty()) {
        return;
    }

    m_state->setLastError(QString());
    if (m_state->isRunning()) {
        m_state->setStatusText(waitingForDataStatus());
    }
}

QString TransportSessionService::waitingForDataStatus() const
{
    if (!m_state) {
        return QString();
    }

    return m_state->config().isTcp()
               ? (m_state->isClientConnected()
                      ? QStringLiteral("TCP client connected, waiting for acquisition data.")
                      : QStringLiteral("TCP listening, waiting for device connection and data."))
               : QStringLiteral("Waiting for acquisition data.");
}

QString TransportSessionService::restoredStatus(bool hasHistory) const
{
    if (!hasHistory) {
        return waitingForDataStatus();
    }

    if (!m_state) {
        return QStringLiteral("Session history restored.");
    }

    if (m_state->config().isTcp()) {
        return m_state->isClientConnected()
                   ? QStringLiteral("Session history restored, TCP client connected, waiting for more acquisition data.")
                   : QStringLiteral("Session history restored, TCP listening for device connection and data.");
    }

    return QStringLiteral("Session history restored, waiting for more acquisition data.");
}

QString TransportSessionService::disconnectedStatus() const
{
    if (!m_state) {
        return QString();
    }

    if (m_state->config().isTcp()) {
        return m_state->hasReceivedData()
                   ? QStringLiteral("TCP client disconnected, waiting for reconnection.")
                   : QStringLiteral("TCP listening, waiting for device connection and data.");
    }

    return QStringLiteral("Waiting for acquisition data.");
}

QString TransportSessionService::receivingStatus(qint64 frameIndex, int channelCount) const
{
    return QStringLiteral("Receiving acquisition data. Latest frame %1, channels %2.")
        .arg(frameIndex)
        .arg(channelCount);
}
