#include "TransportSessionState.h"

TransportSessionState::TransportSessionState(QObject *parent)
    : QObject(parent)
{
}

const TransportConfig &TransportSessionState::config() const
{
    return m_config;
}

void TransportSessionState::setConfig(const TransportConfig &config)
{
    if (m_config.kind == config.kind &&
        m_config.endpoint == config.endpoint &&
        m_config.host == config.host &&
        m_config.port == config.port &&
        m_config.serial.baudRate == config.serial.baudRate &&
        m_config.serial.dataBits == config.serial.dataBits &&
        m_config.serial.stopBits == config.serial.stopBits &&
        m_config.serial.parity == config.serial.parity &&
        m_config.serial.flowControl == config.serial.flowControl) {
        return;
    }

    m_config = config;
    emit configChanged();
}

bool TransportSessionState::isRunning() const
{
    return m_running;
}

void TransportSessionState::setRunning(bool running)
{
    if (m_running == running) {
        return;
    }

    m_running = running;
    emit runtimeChanged();
}

bool TransportSessionState::isClientConnected() const
{
    return m_clientConnected;
}

void TransportSessionState::setClientConnected(bool clientConnected)
{
    if (m_clientConnected == clientConnected) {
        return;
    }

    m_clientConnected = clientConnected;
    emit runtimeChanged();
}

bool TransportSessionState::hasReceivedData() const
{
    return m_hasReceivedData;
}

void TransportSessionState::setHasReceivedData(bool hasReceivedData)
{
    if (m_hasReceivedData == hasReceivedData) {
        return;
    }

    m_hasReceivedData = hasReceivedData;
    emit runtimeChanged();
}

qint64 TransportSessionState::latestFrameIndex() const
{
    return m_latestFrameIndex;
}

void TransportSessionState::setLatestFrameIndex(qint64 latestFrameIndex)
{
    if (m_latestFrameIndex == latestFrameIndex) {
        return;
    }

    m_latestFrameIndex = latestFrameIndex;
    emit runtimeChanged();
}

int TransportSessionState::latestChannelCount() const
{
    return m_latestChannelCount;
}

void TransportSessionState::setLatestChannelCount(int latestChannelCount)
{
    if (m_latestChannelCount == latestChannelCount) {
        return;
    }

    m_latestChannelCount = latestChannelCount;
    emit runtimeChanged();
}

QString TransportSessionState::statusText() const
{
    return m_statusText;
}

void TransportSessionState::setStatusText(const QString &statusText)
{
    if (m_statusText == statusText) {
        return;
    }

    m_statusText = statusText;
    emit statusTextChanged();
}

QString TransportSessionState::lastError() const
{
    return m_lastError;
}

void TransportSessionState::setLastError(const QString &lastError)
{
    if (m_lastError == lastError) {
        return;
    }

    m_lastError = lastError;
    emit lastErrorChanged();
}

void TransportSessionState::resetRuntimeState()
{
    bool runtimeStateChanged = false;

    if (m_running) {
        m_running = false;
        runtimeStateChanged = true;
    }
    if (m_clientConnected) {
        m_clientConnected = false;
        runtimeStateChanged = true;
    }
    if (m_hasReceivedData) {
        m_hasReceivedData = false;
        runtimeStateChanged = true;
    }
    if (m_latestFrameIndex != -1) {
        m_latestFrameIndex = -1;
        runtimeStateChanged = true;
    }
    if (m_latestChannelCount != 0) {
        m_latestChannelCount = 0;
        runtimeStateChanged = true;
    }

    if (runtimeStateChanged) {
        emit runtimeChanged();
    }
}
