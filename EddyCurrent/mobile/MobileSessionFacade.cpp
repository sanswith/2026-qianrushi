#include "MobileSessionFacade.h"

#include "ChannelModel.h"
#include "FrameProcessingService.h"
#include "ImportedPlaybackService.h"
#include "ImportedSessionData.h"
#include "ImportedSessionService.h"
#include "ImportedSessionState.h"
#include "LiveTcpCaptureService.h"
#include "LiveSessionRecordingService.h"
#include "RecentSessionCatalogService.h"
#include "SignalFilterProcessor.h"
#include "StoragePathManager.h"
#include "TransportSessionService.h"
#include "TransportSessionState.h"
#include "TransportTypes.h"

#include <QDir>
#include <QFileInfo>
#include <QAbstractSocket>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QUrl>
#include <QVariantMap>
#include <QtGlobal>

MobileSessionFacade::MobileSessionFacade(QObject *parent)
    : QObject(parent)
    , m_transportService(new TransportSessionService(this))
    , m_transportState(m_transportService->state())
    , m_importedSessionService(new ImportedSessionService(this))
    , m_importedSessionState(m_importedSessionService->state())
    , m_liveTcpCapture(new LiveTcpCaptureService(this))
    , m_liveSessionRecording(new LiveSessionRecordingService(this))
    , m_recentSessionCatalog(new RecentSessionCatalogService(this))
    , m_importedData(new ImportedSessionData(this))
    , m_importedPlayback(new ImportedPlaybackService(this))
    , m_displayChannelModel(new ChannelModel(this))
    , m_importFilter(new SignalFilterProcessor())
{
    m_importFilter->setCutoffFrequency(20.0);
    m_liveTcpCapture->setTransportSessionService(m_transportService);
    m_liveTcpCapture->setFilterProcessor(m_importFilter);
    connect(m_liveTcpCapture, &LiveTcpCaptureService::previewChanged,
            this, [this]() {
                syncDisplayChannelCount();
                emit livePreviewChanged();
                emit displayRangeChanged();
            });
    connect(m_liveTcpCapture, &LiveTcpCaptureService::errorOccurred,
            this, &MobileSessionFacade::setLastError);
    if (m_liveSessionRecording) {
        connect(m_liveTcpCapture, &LiveTcpCaptureService::dataParsed,
                m_liveSessionRecording, &LiveSessionRecordingService::recordFrame);
        connect(m_liveSessionRecording, &LiveSessionRecordingService::sessionChanged,
                this, [this]() {
                    refreshRecentSessions();
                    emit liveSessionChanged();
                });
        connect(m_liveSessionRecording, &LiveSessionRecordingService::errorOccurred,
                this, &MobileSessionFacade::setLastError);
        connect(m_liveSessionRecording, &LiveSessionRecordingService::exportCompleted,
                this, [this](const QString &) {
                    refreshRecentSessions();
                    emit liveSessionChanged();
                });
    }
    if (m_recentSessionCatalog) {
        connect(m_recentSessionCatalog, &RecentSessionCatalogService::entriesChanged,
                this, &MobileSessionFacade::recentSessionsChanged);
    }
    m_importedPlayback->setImportedSessionData(m_importedData);
    m_importedPlayback->setFilterProcessor(m_importFilter);
    connect(m_importedPlayback, &ImportedPlaybackService::playbackChanged,
            this, [this]() {
                syncDisplayChannelCount();
                emit playbackChanged();
                emit displayRangeChanged();
            });
    if (m_displayChannelModel) {
        connect(m_displayChannelModel, &ChannelModel::channelCountChanged,
                this, &MobileSessionFacade::displayChannelsChanged);
        connect(m_displayChannelModel, &ChannelModel::channelVisibilityChanged,
                this, &MobileSessionFacade::displayChannelsChanged);
        connect(m_displayChannelModel, &ChannelModel::channelsReset,
                this, &MobileSessionFacade::displayChannelsChanged);
    }
    connectTransportState();
    connectImportedState();
    refreshRecentSessions();
    syncDisplayChannelCount();
}

MobileSessionFacade::~MobileSessionFacade()
{
    delete m_importFilter;
}

void MobileSessionFacade::setTransportSessionService(TransportSessionService *service)
{
    if (m_transportService == service || !service) {
        return;
    }

    disconnectTransportState();
    if (m_transportService && m_transportService->parent() == this) {
        m_transportService->deleteLater();
    } else if (m_transportState && m_transportState->parent() == this) {
        m_transportState->deleteLater();
    }

    m_transportService = service;
    m_transportState = m_transportService->state();
    if (m_liveTcpCapture) {
        m_liveTcpCapture->setTransportSessionService(m_transportService);
    }
    connectTransportState();
    emit transportConfigChanged();
    emit transportRuntimeChanged();
    emit transportStatusChanged();
    emit transportLastErrorChanged();
}

void MobileSessionFacade::setTransportSessionState(TransportSessionState *state)
{
    if (m_transportState == state || !state) {
        return;
    }

    disconnectTransportState();
    if (m_transportService && m_transportService->parent() == this) {
        m_transportService->deleteLater();
        m_transportService = nullptr;
    } else if (m_transportState && m_transportState->parent() == this) {
        m_transportState->deleteLater();
    }

    m_transportState = state;
    if (m_liveTcpCapture) {
        m_liveTcpCapture->setTransportSessionService(nullptr);
    }
    connectTransportState();
    emit transportConfigChanged();
    emit transportRuntimeChanged();
    emit transportStatusChanged();
    emit transportLastErrorChanged();
}

QString MobileSessionFacade::appVersion() const
{
    return QStringLiteral(APP_VERSION_STRING);
}

QString MobileSessionFacade::storageRootDirectory() const
{
    return StoragePathManager::defaultStorageRootDirectory();
}

QString MobileSessionFacade::csvDirectory() const
{
    return StoragePathManager::csvDirectory();
}

QString MobileSessionFacade::imageDirectory() const
{
    return StoragePathManager::imageDirectory();
}

QString MobileSessionFacade::storageStatusText() const
{
    return m_storageStatusText;
}

bool MobileSessionFacade::storageReady() const
{
    return m_storageReady;
}

bool MobileSessionFacade::startupAdaptiveWindowEnabled() const
{
    return StoragePathManager::startupAdaptiveWindowEnabled();
}

bool MobileSessionFacade::startupAutoCalibrationEnabled() const
{
    return StoragePathManager::startupAutoCalibrationEnabled();
}

bool MobileSessionFacade::startupFilterEnabled() const
{
    return StoragePathManager::startupFilterEnabled();
}

bool MobileSessionFacade::darkTheme() const
{
    return StoragePathManager::themeMode() == QStringLiteral("dark");
}

QString MobileSessionFacade::transportKind() const
{
    if (!m_transportState) {
        return QStringLiteral("tcp");
    }
    return m_transportState->config().kind == TransportKind::Tcp
               ? QStringLiteral("tcp")
               : QStringLiteral("serial");
}

QString MobileSessionFacade::transportHost() const
{
    return m_transportState ? m_transportState->config().host : QString();
}

int MobileSessionFacade::transportPort() const
{
    return m_transportState ? m_transportState->config().port : 0;
}

QString MobileSessionFacade::transportSerialEndpoint() const
{
    return m_transportState ? m_transportState->config().endpoint : QString();
}

QStringList MobileSessionFacade::localIpv4Addresses() const
{
    QStringList addresses;
    const QList<QHostAddress> candidates = QNetworkInterface::allAddresses();
    for (const QHostAddress &address : candidates) {
        if (address.protocol() != QAbstractSocket::IPv4Protocol || address.isLoopback()) {
            continue;
        }

        const QString text = address.toString();
        if (!addresses.contains(text)) {
            addresses.append(text);
        }
    }

    return addresses;
}

QString MobileSessionFacade::preferredLocalIpv4Address() const
{
    const QStringList addresses = localIpv4Addresses();
    return addresses.isEmpty() ? QString() : addresses.first();
}

QString MobileSessionFacade::tcpListenerEndpointSummary() const
{
    if (!m_transportState || m_transportState->config().kind != TransportKind::Tcp) {
        return QStringLiteral("TCP listener is not selected.");
    }

    const TransportConfig config = m_transportState->config();
    const QString host = config.host.trimmed();
    const QString portText = QString::number(config.port);
    const QString preferredAddress = preferredLocalIpv4Address();

    if (host.isEmpty()) {
        return preferredAddress.isEmpty()
                   ? QStringLiteral("Choose a local tablet IP before starting TCP capture.")
                   : QStringLiteral("Suggested listener endpoint: %1:%2").arg(preferredAddress, portText);
    }

    if (!preferredAddress.isEmpty() && host != preferredAddress) {
        return QStringLiteral("Configured listener: %1:%2 | preferred local IP: %3")
            .arg(host, portText, preferredAddress);
    }

    return QStringLiteral("Configured listener: %1:%2").arg(host, portText);
}

bool MobileSessionFacade::transportRunning() const
{
    return m_transportState && m_transportState->isRunning();
}

bool MobileSessionFacade::transportClientConnected() const
{
    return m_transportState && m_transportState->isClientConnected();
}

bool MobileSessionFacade::transportHasReceivedData() const
{
    return m_transportState && m_transportState->hasReceivedData();
}

qint64 MobileSessionFacade::transportLatestFrameIndex() const
{
    return m_transportState ? m_transportState->latestFrameIndex() : -1;
}

int MobileSessionFacade::transportLatestChannelCount() const
{
    return m_transportState ? m_transportState->latestChannelCount() : 0;
}

QString MobileSessionFacade::transportStatusText() const
{
    return m_transportState ? m_transportState->statusText() : QString();
}

QString MobileSessionFacade::transportLastError() const
{
    return m_transportState ? m_transportState->lastError() : QString();
}

QString MobileSessionFacade::displaySourceMode() const
{
    return m_displaySourceMode;
}

bool MobileSessionFacade::displayShowingImported() const
{
    return m_displaySourceMode == QStringLiteral("imported");
}

bool MobileSessionFacade::displayShowingLive() const
{
    return m_displaySourceMode == QStringLiteral("live");
}

QString MobileSessionFacade::displayLayoutMode() const
{
    return m_displayLayoutMode;
}

bool MobileSessionFacade::displayShowingFocusLayout() const
{
    return m_displayLayoutMode == QStringLiteral("focus");
}

bool MobileSessionFacade::displayShowingCompareLayout() const
{
    return m_displayLayoutMode == QStringLiteral("compare");
}

QString MobileSessionFacade::displayVisualizationMode() const
{
    return m_displayVisualizationMode;
}

bool MobileSessionFacade::displayShowingWaveform() const
{
    return m_displayVisualizationMode == QStringLiteral("waveform");
}

bool MobileSessionFacade::displayShowingHeatmap() const
{
    return m_displayVisualizationMode == QStringLiteral("heatmap");
}

QString MobileSessionFacade::displayRangeMode() const
{
    return m_displayRangeMode;
}

bool MobileSessionFacade::displayRangeAutomatic() const
{
    return m_displayRangeMode != QStringLiteral("manual");
}

double MobileSessionFacade::displayManualRangeMin() const
{
    return m_displayManualRangeMin;
}

double MobileSessionFacade::displayManualRangeMax() const
{
    return m_displayManualRangeMax;
}

double MobileSessionFacade::displayAutoRangeMin() const
{
    double minValue = -1.0;
    double maxValue = 1.0;
    currentAutoDisplayRange(&minValue, &maxValue);
    return minValue;
}

double MobileSessionFacade::displayAutoRangeMax() const
{
    double minValue = -1.0;
    double maxValue = 1.0;
    currentAutoDisplayRange(&minValue, &maxValue);
    return maxValue;
}

double MobileSessionFacade::displayActiveRangeMin() const
{
    return displayRangeAutomatic() ? displayAutoRangeMin() : m_displayManualRangeMin;
}

double MobileSessionFacade::displayActiveRangeMax() const
{
    return displayRangeAutomatic() ? displayAutoRangeMax() : m_displayManualRangeMax;
}

qint64 MobileSessionFacade::livePreviewLatestFrameIndex() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->latestFrameIndex() : -1;
}

bool MobileSessionFacade::liveRecordingEnabled() const
{
    return m_liveSessionRecording && m_liveSessionRecording->recordingEnabled();
}

QString MobileSessionFacade::liveSessionFilePath() const
{
    return m_liveSessionRecording ? m_liveSessionRecording->sessionFilePath() : QString();
}

qint64 MobileSessionFacade::liveSessionRecordedFrameCount() const
{
    return m_liveSessionRecording ? m_liveSessionRecording->recordedFrameCount() : 0;
}

qint64 MobileSessionFacade::liveSessionLatestRecordedFrameIndex() const
{
    return m_liveSessionRecording ? m_liveSessionRecording->latestRecordedFrameIndex() : -1;
}

bool MobileSessionFacade::liveSessionHasRecordedFrames() const
{
    return m_liveSessionRecording && m_liveSessionRecording->hasRecordedFrames();
}

QString MobileSessionFacade::liveSessionLastExportedFilePath() const
{
    return m_liveSessionRecording ? m_liveSessionRecording->lastExportedFilePath() : QString();
}

QVariantList MobileSessionFacade::recentSessionEntries() const
{
    return m_recentSessionCatalog ? m_recentSessionCatalog->entries() : QVariantList();
}

int MobileSessionFacade::livePreviewWindowFrameCount() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->previewWindowFrameCount() : 0;
}

int MobileSessionFacade::livePreviewChannelCount() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->previewChannelCount() : 0;
}

QStringList MobileSessionFacade::livePreviewChannelLabels() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->previewChannelLabels() : QStringList();
}

QVariantList MobileSessionFacade::livePreviewCurrentFrameValues() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->previewCurrentFrameValues() : QVariantList();
}

QVariantList MobileSessionFacade::livePreviewWindowPoints() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->previewWindowPoints() : QVariantList();
}

int MobileSessionFacade::liveHeatmapFrameCount() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->heatmapFrameCount() : 0;
}

int MobileSessionFacade::liveHeatmapChannelCount() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->heatmapChannelCount() : 0;
}

double MobileSessionFacade::liveHeatmapValueMin() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->heatmapValueMin() : 0.0;
}

double MobileSessionFacade::liveHeatmapValueMax() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->heatmapValueMax() : 1.0;
}

QVariantList MobileSessionFacade::liveHeatmapCellValues() const
{
    return m_liveTcpCapture ? m_liveTcpCapture->heatmapCellValues() : QVariantList();
}

QString MobileSessionFacade::importedFilePath() const
{
    return m_importedSessionState ? m_importedSessionState->importedFilePath() : QString();
}

qint64 MobileSessionFacade::importedFrameCount() const
{
    return m_importedSessionState ? m_importedSessionState->frameCount() : 0;
}

int MobileSessionFacade::importedChannelCount() const
{
    return m_importedSessionState ? m_importedSessionState->channelCount() : 0;
}

QString MobileSessionFacade::importedStatusText() const
{
    return m_importedSessionState ? m_importedSessionState->statusText() : QString();
}

QString MobileSessionFacade::importedLastError() const
{
    return m_importedSessionState ? m_importedSessionState->lastError() : QString();
}

bool MobileSessionFacade::importFilterEnabled() const
{
    return m_importFilter && m_importFilter->isEnabled();
}

double MobileSessionFacade::importFilterCutoff() const
{
    return m_importFilter ? m_importFilter->cutoffFrequency() : 20.0;
}

QString MobileSessionFacade::lastError() const
{
    return m_lastError;
}

qint64 MobileSessionFacade::playbackCurrentFrameIndex() const
{
    return m_importedPlayback ? m_importedPlayback->currentFrameIndex() : -1;
}

qint64 MobileSessionFacade::playbackLatestFrameIndex() const
{
    return m_importedPlayback ? m_importedPlayback->latestFrameIndex() : -1;
}

int MobileSessionFacade::playbackWindowFrameCount() const
{
    return m_importedPlayback ? m_importedPlayback->windowFrameCount() : 0;
}

int MobileSessionFacade::playbackWindowChannelCount() const
{
    return m_importedPlayback ? m_importedPlayback->windowChannelCount() : 0;
}

QStringList MobileSessionFacade::playbackChannelLabels() const
{
    return m_importedPlayback ? m_importedPlayback->channelLabels() : QStringList();
}

QVariantList MobileSessionFacade::playbackCurrentFrameValues() const
{
    return m_importedPlayback ? m_importedPlayback->currentFrameValues() : QVariantList();
}

QVariantList MobileSessionFacade::playbackWindowPoints() const
{
    return m_importedPlayback ? m_importedPlayback->windowPoints() : QVariantList();
}

int MobileSessionFacade::playbackHeatmapFrameCount() const
{
    return m_importedPlayback ? m_importedPlayback->heatmapFrameCount() : 0;
}

int MobileSessionFacade::playbackHeatmapChannelCount() const
{
    return m_importedPlayback ? m_importedPlayback->heatmapChannelCount() : 0;
}

double MobileSessionFacade::playbackHeatmapValueMin() const
{
    return m_importedPlayback ? m_importedPlayback->heatmapValueMin() : 0.0;
}

double MobileSessionFacade::playbackHeatmapValueMax() const
{
    return m_importedPlayback ? m_importedPlayback->heatmapValueMax() : 1.0;
}

QVariantList MobileSessionFacade::playbackHeatmapCellValues() const
{
    return m_importedPlayback ? m_importedPlayback->heatmapCellValues() : QVariantList();
}

QVariantList MobileSessionFacade::displayChannelEntries() const
{
    return buildDisplayChannelEntries();
}

bool MobileSessionFacade::displayAnyChannelHidden() const
{
    if (!m_displayChannelModel) {
        return false;
    }

    const int count = m_displayChannelModel->channelCount();
    for (int index = 0; index < count; ++index) {
        if (!m_displayChannelModel->isChannelVisible(index)) {
            return true;
        }
    }

    return false;
}

bool MobileSessionFacade::ensureDirectories()
{
    QString error;
    bool ok = StoragePathManager::ensureAllDirectories(&error);
    if (ok && m_liveSessionRecording) {
        ok = m_liveSessionRecording->ensureSessionFile(&error);
    }
    setStorageStatus(ok,
                     ok
                         ? QStringLiteral("Storage directories and live-session CSV are ready.")
                         : error);
    setLastError(ok ? QString() : error);
    emit directoriesChanged();
    emit liveSessionChanged();
    return ok;
}

void MobileSessionFacade::reload()
{
    refreshRecentSessions();
    syncDisplayChannelCount();
    emit directoriesChanged();
    emit startupFlagsChanged();
    emit themeChanged();
    emit networkDiagnosticsChanged();
    emit transportConfigChanged();
    emit transportRuntimeChanged();
    emit transportStatusChanged();
    emit transportLastErrorChanged();
    emit displaySourceModeChanged();
    emit displayLayoutModeChanged();
    emit displayVisualizationModeChanged();
    emit displayRangeChanged();
    emit liveSessionChanged();
    emit recentSessionsChanged();
    emit livePreviewChanged();
}

bool MobileSessionFacade::startLiveCapture()
{
    if (!m_liveTcpCapture || !m_transportState) {
        setLastError(QStringLiteral("Live capture service is not available."));
        return false;
    }

    if (m_transportState->config().kind != TransportKind::Tcp) {
        setLastError(QStringLiteral("Switch to TCP mode before starting live capture."));
        return false;
    }

    QString sessionError;
    if (m_liveSessionRecording && !m_liveSessionRecording->ensureSessionFile(&sessionError)) {
        setLastError(sessionError);
        return false;
    }

    const bool ok = m_liveTcpCapture->start(m_transportState->config());
    if (ok) {
        setLastError(QString());
    }
    return ok;
}

void MobileSessionFacade::stopLiveCapture()
{
    if (!m_liveTcpCapture) {
        return;
    }

    m_liveTcpCapture->stop();
}

void MobileSessionFacade::setLiveRecordingEnabled(bool enabled)
{
    if (!m_liveSessionRecording) {
        return;
    }

    m_liveSessionRecording->setRecordingEnabled(enabled);
}

bool MobileSessionFacade::startNewLiveSession()
{
    if (!m_liveSessionRecording) {
        setLastError(QStringLiteral("Live session recording is not available."));
        return false;
    }

    QString errorMessage;
    if (!m_liveSessionRecording->startNewSession(&errorMessage)) {
        setLastError(errorMessage);
        return false;
    }

    setLastError(QString());
    refreshRecentSessions();
    emit liveSessionChanged();
    return true;
}

bool MobileSessionFacade::exportLiveSessionSnapshot()
{
    if (!m_liveSessionRecording) {
        setLastError(QStringLiteral("Live session recording is not available."));
        return false;
    }

    QString exportPath;
    QString errorMessage;
    if (!m_liveSessionRecording->exportCurrentSessionSnapshot(&exportPath, &errorMessage)) {
        setLastError(errorMessage);
        return false;
    }

    setLastError(QString());
    refreshRecentSessions();
    emit liveSessionChanged();
    return true;
}

bool MobileSessionFacade::importCurrentLiveSession()
{
    if (!m_liveSessionRecording) {
        setLastError(QStringLiteral("Live session recording is not available."));
        return false;
    }

    const QString sessionPath = m_liveSessionRecording->sessionFilePath();
    if (sessionPath.isEmpty()) {
        setLastError(QStringLiteral("The current live session file is not available yet."));
        return false;
    }

    QString flushError;
    if (!m_liveSessionRecording->flushCurrentSession(&flushError)) {
        setLastError(flushError);
        return false;
    }

    return importCsvFileInternal(sessionPath);
}

bool MobileSessionFacade::importLastExportedLiveSession()
{
    if (!m_liveSessionRecording) {
        setLastError(QStringLiteral("Live session recording is not available."));
        return false;
    }

    const QString exportPath = m_liveSessionRecording->lastExportedFilePath();
    if (exportPath.isEmpty()) {
        setLastError(QStringLiteral("No exported live-session snapshot is available yet."));
        return false;
    }

    return importCsvFileInternal(exportPath);
}

bool MobileSessionFacade::importRecentSession(const QString &path)
{
    const QString normalizedPath = QDir::fromNativeSeparators(path.trimmed());
    if (normalizedPath.isEmpty()) {
        setLastError(QStringLiteral("Please choose a recent session file."));
        return false;
    }

    if (m_liveSessionRecording &&
        normalizedPath == QDir::fromNativeSeparators(m_liveSessionRecording->sessionFilePath())) {
        QString flushError;
        if (!m_liveSessionRecording->flushCurrentSession(&flushError)) {
            setLastError(flushError);
            return false;
        }
    }

    return importCsvFileInternal(normalizedPath);
}

void MobileSessionFacade::setDisplaySourceMode(const QString &mode)
{
    const QString normalized =
        mode.trimmed().compare(QStringLiteral("live"), Qt::CaseInsensitive) == 0
            ? QStringLiteral("live")
            : QStringLiteral("imported");
    if (m_displaySourceMode == normalized) {
        return;
    }

    m_displaySourceMode = normalized;
    syncDisplayChannelCount();
    emit displaySourceModeChanged();
    emit displayRangeChanged();
}

void MobileSessionFacade::setDisplayLayoutMode(const QString &mode)
{
    const QString normalized =
        mode.trimmed().compare(QStringLiteral("focus"), Qt::CaseInsensitive) == 0
            ? QStringLiteral("focus")
            : QStringLiteral("compare");
    if (m_displayLayoutMode == normalized) {
        return;
    }

    m_displayLayoutMode = normalized;
    emit displayLayoutModeChanged();
}

void MobileSessionFacade::setDisplayVisualizationMode(const QString &mode)
{
    const QString normalized =
        mode.trimmed().compare(QStringLiteral("heatmap"), Qt::CaseInsensitive) == 0
            ? QStringLiteral("heatmap")
            : QStringLiteral("waveform");
    if (m_displayVisualizationMode == normalized) {
        return;
    }

    m_displayVisualizationMode = normalized;
    emit displayVisualizationModeChanged();
    emit displayRangeChanged();
}

void MobileSessionFacade::setDisplayRangeMode(const QString &mode)
{
    const QString normalized =
        mode.trimmed().compare(QStringLiteral("manual"), Qt::CaseInsensitive) == 0
            ? QStringLiteral("manual")
            : QStringLiteral("auto");
    if (m_displayRangeMode == normalized) {
        return;
    }

    if (normalized == QStringLiteral("manual")) {
        captureDisplayRangeFromCurrentSource();
    }

    m_displayRangeMode = normalized;
    emit displayRangeChanged();
}

void MobileSessionFacade::setDisplayManualRangeMin(double value)
{
    if (!qIsFinite(value)) {
        return;
    }

    double nextMin = value;
    double nextMax = m_displayManualRangeMax;
    if (nextMin >= nextMax) {
        nextMax = nextMin + 1.0;
    }

    if (qFuzzyCompare(m_displayManualRangeMin, nextMin) &&
        qFuzzyCompare(m_displayManualRangeMax, nextMax)) {
        return;
    }

    m_displayManualRangeMin = nextMin;
    m_displayManualRangeMax = nextMax;
    emit displayRangeChanged();
}

void MobileSessionFacade::setDisplayManualRangeMax(double value)
{
    if (!qIsFinite(value)) {
        return;
    }

    double nextMin = m_displayManualRangeMin;
    double nextMax = value;
    if (nextMax <= nextMin) {
        nextMin = nextMax - 1.0;
    }

    if (qFuzzyCompare(m_displayManualRangeMin, nextMin) &&
        qFuzzyCompare(m_displayManualRangeMax, nextMax)) {
        return;
    }

    m_displayManualRangeMin = nextMin;
    m_displayManualRangeMax = nextMax;
    emit displayRangeChanged();
}

void MobileSessionFacade::captureDisplayRangeFromCurrentSource()
{
    double minValue = -1.0;
    double maxValue = 1.0;
    currentAutoDisplayRange(&minValue, &maxValue);

    if (qFuzzyCompare(m_displayManualRangeMin, minValue) &&
        qFuzzyCompare(m_displayManualRangeMax, maxValue)) {
        return;
    }

    m_displayManualRangeMin = minValue;
    m_displayManualRangeMax = maxValue;
    emit displayRangeChanged();
}

void MobileSessionFacade::setTransportKind(const QString &kind)
{
    if (!m_transportState) {
        return;
    }

    const TransportKind nextKind =
        kind.trimmed().compare(QStringLiteral("serial"), Qt::CaseInsensitive) == 0
            ? TransportKind::Serial
            : TransportKind::Tcp;
    TransportConfig config = m_transportState->config();
    if (config.kind == nextKind) {
        return;
    }

    config.kind = nextKind;
    m_transportState->setConfig(config);
}

void MobileSessionFacade::setTransportHost(const QString &host)
{
    if (!m_transportState) {
        return;
    }
    const QString normalized = host.trimmed();
    TransportConfig config = m_transportState->config();
    if (config.host == normalized) {
        return;
    }

    config.host = normalized;
    m_transportState->setConfig(config);
}

void MobileSessionFacade::setTransportPort(int port)
{
    if (!m_transportState) {
        return;
    }
    const quint16 normalized = static_cast<quint16>(qBound(1, port, 65535));
    TransportConfig config = m_transportState->config();
    if (config.port == normalized) {
        return;
    }

    config.port = normalized;
    m_transportState->setConfig(config);
}

void MobileSessionFacade::setTransportSerialEndpoint(const QString &endpoint)
{
    if (!m_transportState) {
        return;
    }
    const QString normalized = endpoint.trimmed();
    TransportConfig config = m_transportState->config();
    if (config.endpoint == normalized) {
        return;
    }

    config.endpoint = normalized;
    m_transportState->setConfig(config);
}

void MobileSessionFacade::setLivePreviewWindowFrameCount(int frameCount)
{
    if (m_liveTcpCapture) {
        m_liveTcpCapture->setPreviewWindowFrameCount(frameCount);
    }
}

bool MobileSessionFacade::importCsvFile(const QString &filePath)
{
    return importCsvFileInternal(filePath);
}

bool MobileSessionFacade::importCsvFileUrl(const QUrl &fileUrl)
{
    return importCsvFileInternal(fileUrl.toString());
}

bool MobileSessionFacade::importCsvFileInternal(const QString &pathOrUrl)
{
    if (!m_importedData) {
        if (m_importedSessionService) {
            m_importedSessionService->setImportError(QStringLiteral("Import service is not available."));
        }
        setLastError(QStringLiteral("Import service is not available."));
        return false;
    }

    QString normalizationError;
    const QString normalizedPath =
        normalizeImportPath(pathOrUrl, &normalizationError);
    if (!normalizationError.isEmpty()) {
        if (m_importedSessionService) {
            m_importedSessionService->setImportError(normalizationError);
        }
        setLastError(normalizationError);
        return false;
    }
    if (normalizedPath.isEmpty()) {
        if (m_importedSessionService) {
            m_importedSessionService->setImportError(QStringLiteral("Please enter a CSV file path."));
        }
        setLastError(QStringLiteral("Please enter a CSV file path."));
        return false;
    }

    const QFileInfo fileInfo(normalizedPath);
    const bool isContentUri =
        normalizedPath.startsWith(QStringLiteral("content://"), Qt::CaseInsensitive);
    if (!isContentUri && (!fileInfo.exists() || !fileInfo.isFile())) {
        if (m_importedSessionService) {
            m_importedSessionService->setImportError(QStringLiteral("The selected CSV file does not exist."));
        }
        setLastError(QStringLiteral("The selected CSV file does not exist."));
        return false;
    }

    const QString importSource = isContentUri ? normalizedPath : fileInfo.absoluteFilePath();

    QString errorMessage;
    if (!m_importedData->importCsvFile(importSource, &errorMessage)) {
        if (m_importedSessionService) {
            m_importedSessionService->setImportError(
                errorMessage.isEmpty()
                    ? QStringLiteral("Failed to import the CSV file.")
                    : errorMessage);
        }
        setLastError(errorMessage.isEmpty()
                         ? QStringLiteral("Failed to import the CSV file.")
                         : errorMessage);
        return false;
    }

    const int importedChannelCount = m_importedData->maxChannelCount();

    if (m_importFilter) {
        m_importFilter->reset();
        if (m_importFilter->isEnabled()) {
            const qint64 previewEnd = qMin<qint64>(m_importedData->latestFrameIndex(), 599);
            const QList<FrameRecord> previewFrames =
                m_importedData->readRange(0, previewEnd);
            const QList<FrameRecord> processedFrames =
                FrameProcessingService::processForDisplay(previewFrames, m_importFilter);
            Q_UNUSED(processedFrames);
        }
    }

    if (m_importedSessionService) {
        m_importedSessionService->markImportSucceeded(
            m_importedData->importedFilePath(),
            m_importedData->frameCount(),
            importedChannelCount);
    }

    if (m_importedPlayback) {
        m_importedPlayback->refresh();
    }
    setLastError(QString());
    if (m_displaySourceMode != QStringLiteral("imported")) {
        m_displaySourceMode = QStringLiteral("imported");
        emit displaySourceModeChanged();
    }
    if (m_displayLayoutMode != QStringLiteral("compare")) {
        m_displayLayoutMode = QStringLiteral("compare");
        emit displayLayoutModeChanged();
    }
    syncDisplayChannelCount();
    emit displayRangeChanged();
    return true;
}

QString MobileSessionFacade::normalizeImportPath(const QString &pathOrUrl,
                                                 QString *errorMessage) const
{
    if (errorMessage) {
        errorMessage->clear();
    }

    const QString trimmed = pathOrUrl.trimmed();
    if (trimmed.isEmpty()) {
        return QString();
    }

    const QUrl url = QUrl::fromUserInput(trimmed);
    if (!url.isValid() || url.scheme().isEmpty()) {
        return QDir::fromNativeSeparators(trimmed);
    }

    if (url.isLocalFile()) {
        return QDir::fromNativeSeparators(url.toLocalFile());
    }

    if (url.scheme().compare(QStringLiteral("content"), Qt::CaseInsensitive) == 0) {
        return trimmed;
    }

    if (errorMessage) {
        *errorMessage = QStringLiteral("Unsupported file URL: %1").arg(trimmed);
    }
    return QString();
}

void MobileSessionFacade::clearImportedData()
{
    if (m_importedData) {
        m_importedData->clear();
    }
    if (m_importFilter) {
        m_importFilter->reset();
    }

    if (m_importedSessionService) {
        m_importedSessionService->markImportedCleared();
    }
    if (m_importedPlayback) {
        m_importedPlayback->refresh();
    }
    setLastError(QString());
    emit displayRangeChanged();
}

void MobileSessionFacade::setImportFilterEnabled(bool enabled)
{
    if (!m_importFilter) {
        return;
    }
    if (m_importFilter->isEnabled() == enabled) {
        return;
    }

    m_importFilter->setEnabled(enabled);
    emit importFilterChanged();

    if (m_liveTcpCapture) {
        m_liveTcpCapture->refreshPreview();
    }

    const QString currentImportedPath = importedFilePath();
    if (!currentImportedPath.isEmpty()) {
        importCsvFile(currentImportedPath);
    }
}

void MobileSessionFacade::setImportFilterCutoff(double cutoff)
{
    if (!m_importFilter) {
        return;
    }

    const double oldCutoff = m_importFilter->cutoffFrequency();
    m_importFilter->setCutoffFrequency(cutoff);
    if (qFuzzyCompare(oldCutoff, m_importFilter->cutoffFrequency())) {
        return;
    }

    emit importFilterChanged();

    if (m_liveTcpCapture) {
        m_liveTcpCapture->refreshPreview();
    }

    const QString currentImportedPath = importedFilePath();
    if (!currentImportedPath.isEmpty() && m_importFilter->isEnabled()) {
        importCsvFile(currentImportedPath);
    } else if (m_importedPlayback) {
        m_importedPlayback->refresh();
    }
}

void MobileSessionFacade::setPlaybackCurrentFrameIndex(qint64 frameIndex)
{
    if (m_importedPlayback) {
        m_importedPlayback->setCurrentFrameIndex(frameIndex);
    }
}

void MobileSessionFacade::stepPlaybackFrame(int delta)
{
    if (m_importedPlayback) {
        m_importedPlayback->stepFrame(delta);
    }
}

void MobileSessionFacade::setPlaybackWindowFrameCount(int frameCount)
{
    if (m_importedPlayback) {
        m_importedPlayback->setWindowFrameCount(frameCount);
    }
}

void MobileSessionFacade::setDisplayChannelVisible(int index, bool visible)
{
    if (!m_displayChannelModel) {
        return;
    }

    m_displayChannelModel->setChannelVisible(index, visible);
}

void MobileSessionFacade::setAllDisplayChannelsVisible(bool visible)
{
    if (!m_displayChannelModel) {
        return;
    }

    m_displayChannelModel->setAllVisible(visible);
}

void MobileSessionFacade::setLastError(const QString &error)
{
    if (m_lastError == error) {
        return;
    }

    m_lastError = error;
    emit lastErrorChanged();
}

void MobileSessionFacade::setStorageStatus(bool ready, const QString &message)
{
    const QString nextMessage = message.trimmed().isEmpty()
        ? (ready
            ? QStringLiteral("Storage is ready.")
            : QStringLiteral("Storage is not ready."))
        : message.trimmed();

    if (m_storageReady == ready && m_storageStatusText == nextMessage) {
        return;
    }

    m_storageReady = ready;
    m_storageStatusText = nextMessage;
    emit storageStatusChanged();
}

void MobileSessionFacade::syncDisplayChannelCount()
{
    if (!m_displayChannelModel) {
        return;
    }

    const int channelCount = displayShowingImported()
                                 ? playbackWindowChannelCount()
                                 : livePreviewChannelCount();
    const int currentCount = m_displayChannelModel->channelCount();
    if (channelCount < currentCount) {
        m_displayChannelModel->reset();
    }
    if (channelCount > 0) {
        m_displayChannelModel->ensureChannelCount(channelCount);
    }
    emit displayChannelsChanged();
}

QVariantList MobileSessionFacade::buildDisplayChannelEntries() const
{
    QVariantList entries;
    if (!m_displayChannelModel) {
        return entries;
    }

    const QStringList labels = displayShowingImported()
                                   ? playbackChannelLabels()
                                   : livePreviewChannelLabels();
    const int count = m_displayChannelModel->channelCount();
    entries.reserve(count);
    for (int index = 0; index < count; ++index) {
        QVariantMap entry;
        entry.insert(QStringLiteral("index"), index);
        entry.insert(QStringLiteral("label"),
                     index < labels.size()
                         ? labels.at(index)
                         : QStringLiteral("CH %1").arg(index + 1));
        entry.insert(QStringLiteral("visible"), m_displayChannelModel->isChannelVisible(index));
        entry.insert(QStringLiteral("color"), m_displayChannelModel->channelColor(index).name());
        entries.append(entry);
    }

    return entries;
}

bool MobileSessionFacade::currentAutoDisplayRange(double *minValue, double *maxValue) const
{
    double nextMin = -1.0;
    double nextMax = 1.0;
    bool hasRange = false;

    if (displayShowingImported()) {
        if (displayShowingHeatmap()) {
            if (m_importedPlayback && m_importedPlayback->heatmapFrameCount() > 0) {
                nextMin = m_importedPlayback->heatmapValueMin();
                nextMax = m_importedPlayback->heatmapValueMax();
                hasRange = true;
            }
        } else if (m_importedPlayback && m_importedPlayback->latestFrameIndex() >= 0) {
            nextMin = m_importedPlayback->previewValueMin();
            nextMax = m_importedPlayback->previewValueMax();
            hasRange = true;
        }
    } else {
        if (displayShowingHeatmap()) {
            if (m_liveTcpCapture && m_liveTcpCapture->heatmapFrameCount() > 0) {
                nextMin = m_liveTcpCapture->heatmapValueMin();
                nextMax = m_liveTcpCapture->heatmapValueMax();
                hasRange = true;
            }
        } else if (m_liveTcpCapture && m_liveTcpCapture->latestFrameIndex() >= 0) {
            nextMin = m_liveTcpCapture->previewValueMin();
            nextMax = m_liveTcpCapture->previewValueMax();
            hasRange = true;
        }
    }

    if (!hasRange || !qIsFinite(nextMin) || !qIsFinite(nextMax) ||
        qAbs(nextMax - nextMin) < 0.0001) {
        nextMin = -1.0;
        nextMax = 1.0;
        hasRange = false;
    }

    if (minValue) {
        *minValue = nextMin;
    }
    if (maxValue) {
        *maxValue = nextMax;
    }
    return hasRange;
}

void MobileSessionFacade::refreshRecentSessions()
{
    if (!m_recentSessionCatalog) {
        return;
    }

    if (m_liveSessionRecording) {
        m_recentSessionCatalog->setCurrentSessionFilePath(m_liveSessionRecording->sessionFilePath());
        m_recentSessionCatalog->setLastExportedFilePath(
            m_liveSessionRecording->lastExportedFilePath());
    }

    m_recentSessionCatalog->refresh();
}

void MobileSessionFacade::connectTransportState()
{
    if (!m_transportState) {
        return;
    }

    connect(m_transportState, &TransportSessionState::configChanged,
            this, &MobileSessionFacade::transportConfigChanged);
    connect(m_transportState, &TransportSessionState::runtimeChanged,
            this, &MobileSessionFacade::transportRuntimeChanged);
    connect(m_transportState, &TransportSessionState::statusTextChanged,
            this, &MobileSessionFacade::transportStatusChanged);
    connect(m_transportState, &TransportSessionState::lastErrorChanged,
            this, &MobileSessionFacade::transportLastErrorChanged);
}

void MobileSessionFacade::disconnectTransportState()
{
    if (!m_transportState) {
        return;
    }

    disconnect(m_transportState, nullptr, this, nullptr);
}

void MobileSessionFacade::connectImportedState()
{
    if (!m_importedSessionState) {
        return;
    }

    connect(m_importedSessionState, &ImportedSessionState::metadataChanged,
            this, &MobileSessionFacade::importedDataChanged);
    connect(m_importedSessionState, &ImportedSessionState::statusTextChanged,
            this, &MobileSessionFacade::importedStatusChanged);
    connect(m_importedSessionState, &ImportedSessionState::lastErrorChanged,
            this, &MobileSessionFacade::importedLastErrorChanged);
}

void MobileSessionFacade::disconnectImportedState()
{
    if (!m_importedSessionState) {
        return;
    }

    disconnect(m_importedSessionState, nullptr, this, nullptr);
}
