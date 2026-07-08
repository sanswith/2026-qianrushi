#include "LiveTcpCaptureService.h"

#include <QAbstractSocket>
#include <QHostAddress>
#include <QNetworkProxy>
#include <QTcpServer>
#include <QTcpSocket>
#include "FramePreviewService.h"
#include "SignalFilterProcessor.h"
#include "TcpFrameStreamDecoder.h"
#include "TransportSessionService.h"
#include "TransportTypes.h"

namespace {
constexpr int kDefaultPreviewWindowFrameCount = 180;
constexpr int kMinPreviewWindowFrameCount = 20;
constexpr int kMaxPreviewWindowFrameCount = 600;
}

LiveTcpCaptureService::LiveTcpCaptureService(QObject *parent)
    : QObject(parent)
    , m_server(new QTcpServer(this))
    , m_decoder(new TcpFrameStreamDecoder())
{
    if (m_server) {
        m_server->setProxy(QNetworkProxy::NoProxy);
        connect(m_server, &QTcpServer::newConnection,
                this, &LiveTcpCaptureService::onNewConnection);
    }
}

LiveTcpCaptureService::~LiveTcpCaptureService()
{
    delete m_decoder;
}

void LiveTcpCaptureService::setTransportSessionService(TransportSessionService *service)
{
    m_transportService = service;
}

void LiveTcpCaptureService::setTransportSessionFrameUpdatesEnabled(bool enabled)
{
    m_transportSessionFrameUpdatesEnabled = enabled;
}

void LiveTcpCaptureService::setFilterProcessor(SignalFilterProcessor *filterProcessor)
{
    if (m_filterProcessor == filterProcessor) {
        return;
    }

    m_filterProcessor = filterProcessor;
    refreshPreview();
}

bool LiveTcpCaptureService::isRunning() const
{
    return m_server && m_server->isListening();
}

bool LiveTcpCaptureService::isClientConnected() const
{
    return m_socket && m_socket->state() == QAbstractSocket::ConnectedState;
}

qint64 LiveTcpCaptureService::latestFrameIndex() const
{
    return m_latestFrameIndex;
}

int LiveTcpCaptureService::previewWindowFrameCount() const
{
    return m_previewWindowFrameCount;
}

int LiveTcpCaptureService::previewChannelCount() const
{
    return m_snapshot.windowChannelCount;
}

double LiveTcpCaptureService::previewValueMin() const
{
    return m_snapshot.valueMin;
}

double LiveTcpCaptureService::previewValueMax() const
{
    return m_snapshot.valueMax;
}

QStringList LiveTcpCaptureService::previewChannelLabels() const
{
    return m_snapshot.channelLabels;
}

QVariantList LiveTcpCaptureService::previewCurrentFrameValues() const
{
    return m_snapshot.currentFrameValues;
}

QVariantList LiveTcpCaptureService::previewWindowPoints() const
{
    return m_snapshot.windowPoints;
}

int LiveTcpCaptureService::heatmapFrameCount() const
{
    return m_heatmapSnapshot.frameCount;
}

int LiveTcpCaptureService::heatmapChannelCount() const
{
    return m_heatmapSnapshot.channelCount;
}

double LiveTcpCaptureService::heatmapValueMin() const
{
    return m_heatmapSnapshot.valueMin;
}

double LiveTcpCaptureService::heatmapValueMax() const
{
    return m_heatmapSnapshot.valueMax;
}

QVariantList LiveTcpCaptureService::heatmapCellValues() const
{
    return m_heatmapSnapshot.cellValues;
}

bool LiveTcpCaptureService::start(const TransportConfig &config)
{
    if (config.kind != TransportKind::Tcp) {
        const QString message = QStringLiteral("Live mobile capture currently supports TCP mode only.");
        setLastError(message);
        return false;
    }

    if (!m_server) {
        const QString message = QStringLiteral("TCP capture server is not initialized.");
        setLastError(message);
        return false;
    }

    stop();

    const QString validationMessage = invalidConfigMessage(config);
    if (!validationMessage.isEmpty()) {
        setLastError(validationMessage);
        return false;
    }

    const QHostAddress address(config.host);
    if (address.isNull()) {
        const QString message =
            QStringLiteral("Invalid local host IP address: %1").arg(config.host);
        setLastError(message);
        return false;
    }

    if (!m_server->listen(address, config.port)) {
        const QString message =
            QStringLiteral("Failed to start TCP listening: %1").arg(m_server->errorString());
        setLastError(message);
        return false;
    }

    resetRuntime();
    if (m_transportService) {
        m_transportService->setConfig(config);
        m_transportService->markAcquisitionStarted();
    }

    emit runningChanged();
    return true;
}

void LiveTcpCaptureService::stop()
{
    const bool wasRunning = isRunning();
    const bool wasConnected = isClientConnected();

    if (m_socket) {
        detachAndDeleteSocket(m_socket);
        m_socket = nullptr;
    }

    if (m_server && m_server->isListening()) {
        m_server->close();
    }

    resetRuntime();
    if (m_transportService && wasRunning) {
        m_transportService->markAcquisitionStopped();
    }
    if (wasConnected) {
        emit connectionStateChanged(false);
    }

    if (wasRunning) {
        emit runningChanged();
    }
}

bool LiveTcpCaptureService::sendBytes(const QByteArray &data)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState) {
        const QString message = QStringLiteral("TCP is not connected, command send failed.");
        emit errorOccurred(message);
        return false;
    }

    const qint64 written = m_socket->write(data);
    if (written != data.size()) {
        emit errorOccurred(QStringLiteral("TCP send failed: %1").arg(m_socket->errorString()));
        return false;
    }
    if (!m_socket->waitForBytesWritten(100)) {
        emit errorOccurred(QStringLiteral("TCP send timeout: %1").arg(m_socket->errorString()));
        return false;
    }
    return true;
}

void LiveTcpCaptureService::refreshPreview()
{
    rebuildPreview();
    emit previewChanged();
}

void LiveTcpCaptureService::setPreviewWindowFrameCount(int frameCount)
{
    const int normalized =
        qBound(kMinPreviewWindowFrameCount, frameCount, kMaxPreviewWindowFrameCount);
    if (m_previewWindowFrameCount == normalized) {
        return;
    }

    m_previewWindowFrameCount = normalized;
    refreshPreview();
}

void LiveTcpCaptureService::onNewConnection()
{
    if (!m_server) {
        return;
    }

    QTcpSocket *newSocket = m_server->nextPendingConnection();
    if (!newSocket) {
        return;
    }

    newSocket->setProxy(QNetworkProxy::NoProxy);

    if (m_socket) {
        detachAndDeleteSocket(m_socket);
    }

    m_socket = newSocket;
    if (m_decoder) {
        m_decoder->reset();
    }

    if (m_transportService) {
        m_transportService->markTransportConnected(true);
    }
    emit connectionStateChanged(true);

    connect(newSocket, &QTcpSocket::readyRead,
            this, &LiveTcpCaptureService::onSocketReadyRead);
    connect(newSocket, &QTcpSocket::disconnected,
            this, &LiveTcpCaptureService::onSocketDisconnected);
    connect(newSocket, &QTcpSocket::errorOccurred,
            this, [this](QAbstractSocket::SocketError socketError) {
                if (socketError == QAbstractSocket::RemoteHostClosedError) {
                    return;
                }
                onSocketErrorOccurred();
            });
}

void LiveTcpCaptureService::onSocketReadyRead()
{
    if (!m_socket || !m_decoder) {
        return;
    }

    const TcpFrameStreamDecoder::DecodeResult result =
        m_decoder->appendBytes(m_socket->readAll());
    if (result.frames.isEmpty()) {
        return;
    }

    for (const QList<double> &values : result.frames) {
        FrameRecord frame;
        frame.index = ++m_latestFrameIndex;
        frame.timestampMs = frame.index;
        frame.values = values;
        m_frames.append(frame);
        emit dataParsed(values);

        if (m_transportService) {
            m_transportService->markDataReceived();
            if (m_transportSessionFrameUpdatesEnabled) {
                m_transportService->markFrameUpdated(frame.index, values.size());
            }
        }
    }

    rebuildPreview();
    emit previewChanged();
}

void LiveTcpCaptureService::onSocketDisconnected()
{
    if (m_socket) {
        detachAndDeleteSocket(m_socket);
        m_socket = nullptr;
    }

    if (m_decoder) {
        m_decoder->reset();
    }

    if (m_transportService) {
        m_transportService->markTransportConnected(false);
    }
    emit connectionStateChanged(false);
}

void LiveTcpCaptureService::onSocketErrorOccurred()
{
    if (!m_socket) {
        return;
    }

    const QString message =
        QStringLiteral("TCP communication error: %1").arg(m_socket->errorString());
    setLastError(message);
}

void LiveTcpCaptureService::resetRuntime()
{
    if (m_decoder) {
        m_decoder->reset();
    }
    m_frames.clear();
    m_latestFrameIndex = -1;
    m_snapshot = FramePreviewSnapshot();
    m_heatmapSnapshot = FrameHeatmapSnapshot();
    emit previewChanged();
}

void LiveTcpCaptureService::rebuildPreview()
{
    m_snapshot = FramePreviewSnapshot();
    m_heatmapSnapshot = FrameHeatmapSnapshot();

    if (m_frames.isEmpty()) {
        return;
    }

    const int windowSize = qMin(m_previewWindowFrameCount, m_frames.size());
    QList<FrameRecord> rawFrames;
    rawFrames.reserve(windowSize);
    const int startIndex = m_frames.size() - windowSize;
    for (int i = startIndex; i < m_frames.size(); ++i) {
        rawFrames.append(m_frames.at(i));
    }

    const FrameDisplaySnapshot displaySnapshot =
        FramePreviewService::buildDisplaySnapshot(rawFrames, m_filterProcessor);
    m_snapshot = displaySnapshot.preview;
    m_heatmapSnapshot = displaySnapshot.heatmap;
}

void LiveTcpCaptureService::detachAndDeleteSocket(QTcpSocket *socket)
{
    if (!socket) {
        return;
    }

    socket->disconnect(this);
    socket->blockSignals(true);
    if (socket->state() != QAbstractSocket::UnconnectedState) {
        socket->abort();
    }
    socket->deleteLater();
}

void LiveTcpCaptureService::setLastError(const QString &message)
{
    if (m_transportService) {
        m_transportService->setTransportError(message);
    }
    emit errorOccurred(message);
}

QString LiveTcpCaptureService::invalidConfigMessage(const TransportConfig &config) const
{
    if (config.host.trimmed().isEmpty()) {
        return QStringLiteral("The TCP host IP cannot be empty.");
    }
    if (config.port == 0) {
        return QStringLiteral("The TCP port must be greater than zero.");
    }
    return QString();
}
