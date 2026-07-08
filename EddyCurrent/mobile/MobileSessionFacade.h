#ifndef MOBILESESSIONFACADE_H
#define MOBILESESSIONFACADE_H

#include <QObject>
#include <QUrl>
#include <QString>
#include <QStringList>
#include <QVariantList>

struct TransportConfig;
class TransportSessionState;
class TransportSessionService;
class ImportedSessionData;
class ImportedSessionService;
class ImportedSessionState;
class ImportedPlaybackService;
class LiveTcpCaptureService;
class LiveSessionRecordingService;
class RecentSessionCatalogService;
class ChannelModel;
class SignalFilterProcessor;

class MobileSessionFacade : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString storageRootDirectory READ storageRootDirectory NOTIFY directoriesChanged)
    Q_PROPERTY(QString csvDirectory READ csvDirectory NOTIFY directoriesChanged)
    Q_PROPERTY(QString imageDirectory READ imageDirectory NOTIFY directoriesChanged)
    Q_PROPERTY(QString storageStatusText READ storageStatusText NOTIFY storageStatusChanged)
    Q_PROPERTY(bool storageReady READ storageReady NOTIFY storageStatusChanged)
    Q_PROPERTY(bool startupAdaptiveWindowEnabled READ startupAdaptiveWindowEnabled NOTIFY startupFlagsChanged)
    Q_PROPERTY(bool startupAutoCalibrationEnabled READ startupAutoCalibrationEnabled NOTIFY startupFlagsChanged)
    Q_PROPERTY(bool startupFilterEnabled READ startupFilterEnabled NOTIFY startupFlagsChanged)
    Q_PROPERTY(bool darkTheme READ darkTheme NOTIFY themeChanged)
    Q_PROPERTY(QString transportKind READ transportKind NOTIFY transportConfigChanged)
    Q_PROPERTY(QString transportHost READ transportHost NOTIFY transportConfigChanged)
    Q_PROPERTY(int transportPort READ transportPort NOTIFY transportConfigChanged)
    Q_PROPERTY(QString transportSerialEndpoint READ transportSerialEndpoint NOTIFY transportConfigChanged)
    Q_PROPERTY(QStringList localIpv4Addresses READ localIpv4Addresses NOTIFY networkDiagnosticsChanged)
    Q_PROPERTY(QString preferredLocalIpv4Address READ preferredLocalIpv4Address NOTIFY networkDiagnosticsChanged)
    Q_PROPERTY(QString tcpListenerEndpointSummary READ tcpListenerEndpointSummary NOTIFY transportConfigChanged)
    Q_PROPERTY(bool transportRunning READ transportRunning NOTIFY transportRuntimeChanged)
    Q_PROPERTY(bool transportClientConnected READ transportClientConnected NOTIFY transportRuntimeChanged)
    Q_PROPERTY(bool transportHasReceivedData READ transportHasReceivedData NOTIFY transportRuntimeChanged)
    Q_PROPERTY(qint64 transportLatestFrameIndex READ transportLatestFrameIndex NOTIFY transportRuntimeChanged)
    Q_PROPERTY(int transportLatestChannelCount READ transportLatestChannelCount NOTIFY transportRuntimeChanged)
    Q_PROPERTY(QString transportStatusText READ transportStatusText NOTIFY transportStatusChanged)
    Q_PROPERTY(QString transportLastError READ transportLastError NOTIFY transportLastErrorChanged)
    Q_PROPERTY(QString displaySourceMode READ displaySourceMode NOTIFY displaySourceModeChanged)
    Q_PROPERTY(bool displayShowingImported READ displayShowingImported NOTIFY displaySourceModeChanged)
    Q_PROPERTY(bool displayShowingLive READ displayShowingLive NOTIFY displaySourceModeChanged)
    Q_PROPERTY(QString displayLayoutMode READ displayLayoutMode NOTIFY displayLayoutModeChanged)
    Q_PROPERTY(bool displayShowingFocusLayout READ displayShowingFocusLayout NOTIFY displayLayoutModeChanged)
    Q_PROPERTY(bool displayShowingCompareLayout READ displayShowingCompareLayout NOTIFY displayLayoutModeChanged)
    Q_PROPERTY(QString displayVisualizationMode READ displayVisualizationMode NOTIFY displayVisualizationModeChanged)
    Q_PROPERTY(bool displayShowingWaveform READ displayShowingWaveform NOTIFY displayVisualizationModeChanged)
    Q_PROPERTY(bool displayShowingHeatmap READ displayShowingHeatmap NOTIFY displayVisualizationModeChanged)
    Q_PROPERTY(QString displayRangeMode READ displayRangeMode NOTIFY displayRangeChanged)
    Q_PROPERTY(bool displayRangeAutomatic READ displayRangeAutomatic NOTIFY displayRangeChanged)
    Q_PROPERTY(double displayManualRangeMin READ displayManualRangeMin NOTIFY displayRangeChanged)
    Q_PROPERTY(double displayManualRangeMax READ displayManualRangeMax NOTIFY displayRangeChanged)
    Q_PROPERTY(double displayAutoRangeMin READ displayAutoRangeMin NOTIFY displayRangeChanged)
    Q_PROPERTY(double displayAutoRangeMax READ displayAutoRangeMax NOTIFY displayRangeChanged)
    Q_PROPERTY(double displayActiveRangeMin READ displayActiveRangeMin NOTIFY displayRangeChanged)
    Q_PROPERTY(double displayActiveRangeMax READ displayActiveRangeMax NOTIFY displayRangeChanged)
    Q_PROPERTY(bool liveRecordingEnabled READ liveRecordingEnabled NOTIFY liveSessionChanged)
    Q_PROPERTY(QString liveSessionFilePath READ liveSessionFilePath NOTIFY liveSessionChanged)
    Q_PROPERTY(qint64 liveSessionRecordedFrameCount READ liveSessionRecordedFrameCount NOTIFY liveSessionChanged)
    Q_PROPERTY(qint64 liveSessionLatestRecordedFrameIndex READ liveSessionLatestRecordedFrameIndex NOTIFY liveSessionChanged)
    Q_PROPERTY(bool liveSessionHasRecordedFrames READ liveSessionHasRecordedFrames NOTIFY liveSessionChanged)
    Q_PROPERTY(QString liveSessionLastExportedFilePath READ liveSessionLastExportedFilePath NOTIFY liveSessionChanged)
    Q_PROPERTY(QVariantList recentSessionEntries READ recentSessionEntries NOTIFY recentSessionsChanged)
    Q_PROPERTY(qint64 livePreviewLatestFrameIndex READ livePreviewLatestFrameIndex NOTIFY livePreviewChanged)
    Q_PROPERTY(int livePreviewWindowFrameCount READ livePreviewWindowFrameCount NOTIFY livePreviewChanged)
    Q_PROPERTY(int livePreviewChannelCount READ livePreviewChannelCount NOTIFY livePreviewChanged)
    Q_PROPERTY(QStringList livePreviewChannelLabels READ livePreviewChannelLabels NOTIFY livePreviewChanged)
    Q_PROPERTY(QVariantList livePreviewCurrentFrameValues READ livePreviewCurrentFrameValues NOTIFY livePreviewChanged)
    Q_PROPERTY(QVariantList livePreviewWindowPoints READ livePreviewWindowPoints NOTIFY livePreviewChanged)
    Q_PROPERTY(int liveHeatmapFrameCount READ liveHeatmapFrameCount NOTIFY livePreviewChanged)
    Q_PROPERTY(int liveHeatmapChannelCount READ liveHeatmapChannelCount NOTIFY livePreviewChanged)
    Q_PROPERTY(double liveHeatmapValueMin READ liveHeatmapValueMin NOTIFY livePreviewChanged)
    Q_PROPERTY(double liveHeatmapValueMax READ liveHeatmapValueMax NOTIFY livePreviewChanged)
    Q_PROPERTY(QVariantList liveHeatmapCellValues READ liveHeatmapCellValues NOTIFY livePreviewChanged)
    Q_PROPERTY(QString importedFilePath READ importedFilePath NOTIFY importedDataChanged)
    Q_PROPERTY(qint64 importedFrameCount READ importedFrameCount NOTIFY importedDataChanged)
    Q_PROPERTY(int importedChannelCount READ importedChannelCount NOTIFY importedDataChanged)
    Q_PROPERTY(QString importedStatusText READ importedStatusText NOTIFY importedStatusChanged)
    Q_PROPERTY(QString importedLastError READ importedLastError NOTIFY importedLastErrorChanged)
    Q_PROPERTY(bool importFilterEnabled READ importFilterEnabled NOTIFY importFilterChanged)
    Q_PROPERTY(double importFilterCutoff READ importFilterCutoff NOTIFY importFilterChanged)
    Q_PROPERTY(qint64 playbackCurrentFrameIndex READ playbackCurrentFrameIndex NOTIFY playbackChanged)
    Q_PROPERTY(qint64 playbackLatestFrameIndex READ playbackLatestFrameIndex NOTIFY playbackChanged)
    Q_PROPERTY(int playbackWindowFrameCount READ playbackWindowFrameCount NOTIFY playbackChanged)
    Q_PROPERTY(int playbackWindowChannelCount READ playbackWindowChannelCount NOTIFY playbackChanged)
    Q_PROPERTY(QStringList playbackChannelLabels READ playbackChannelLabels NOTIFY playbackChanged)
    Q_PROPERTY(QVariantList playbackCurrentFrameValues READ playbackCurrentFrameValues NOTIFY playbackChanged)
    Q_PROPERTY(QVariantList playbackWindowPoints READ playbackWindowPoints NOTIFY playbackChanged)
    Q_PROPERTY(int playbackHeatmapFrameCount READ playbackHeatmapFrameCount NOTIFY playbackChanged)
    Q_PROPERTY(int playbackHeatmapChannelCount READ playbackHeatmapChannelCount NOTIFY playbackChanged)
    Q_PROPERTY(double playbackHeatmapValueMin READ playbackHeatmapValueMin NOTIFY playbackChanged)
    Q_PROPERTY(double playbackHeatmapValueMax READ playbackHeatmapValueMax NOTIFY playbackChanged)
    Q_PROPERTY(QVariantList playbackHeatmapCellValues READ playbackHeatmapCellValues NOTIFY playbackChanged)
    Q_PROPERTY(QVariantList displayChannelEntries READ displayChannelEntries NOTIFY displayChannelsChanged)
    Q_PROPERTY(bool displayAnyChannelHidden READ displayAnyChannelHidden NOTIFY displayChannelsChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit MobileSessionFacade(QObject *parent = nullptr);
    ~MobileSessionFacade() override;

    void setTransportSessionService(TransportSessionService *service);
    void setTransportSessionState(TransportSessionState *state);

    QString appVersion() const;
    QString storageRootDirectory() const;
    QString csvDirectory() const;
    QString imageDirectory() const;
    QString storageStatusText() const;
    bool storageReady() const;
    bool startupAdaptiveWindowEnabled() const;
    bool startupAutoCalibrationEnabled() const;
    bool startupFilterEnabled() const;
    bool darkTheme() const;
    QString transportKind() const;
    QString transportHost() const;
    int transportPort() const;
    QString transportSerialEndpoint() const;
    QStringList localIpv4Addresses() const;
    QString preferredLocalIpv4Address() const;
    QString tcpListenerEndpointSummary() const;
    bool transportRunning() const;
    bool transportClientConnected() const;
    bool transportHasReceivedData() const;
    qint64 transportLatestFrameIndex() const;
    int transportLatestChannelCount() const;
    QString transportStatusText() const;
    QString transportLastError() const;
    QString displaySourceMode() const;
    bool displayShowingImported() const;
    bool displayShowingLive() const;
    QString displayLayoutMode() const;
    bool displayShowingFocusLayout() const;
    bool displayShowingCompareLayout() const;
    QString displayVisualizationMode() const;
    bool displayShowingWaveform() const;
    bool displayShowingHeatmap() const;
    QString displayRangeMode() const;
    bool displayRangeAutomatic() const;
    double displayManualRangeMin() const;
    double displayManualRangeMax() const;
    double displayAutoRangeMin() const;
    double displayAutoRangeMax() const;
    double displayActiveRangeMin() const;
    double displayActiveRangeMax() const;
    bool liveRecordingEnabled() const;
    QString liveSessionFilePath() const;
    qint64 liveSessionRecordedFrameCount() const;
    qint64 liveSessionLatestRecordedFrameIndex() const;
    bool liveSessionHasRecordedFrames() const;
    QString liveSessionLastExportedFilePath() const;
    QVariantList recentSessionEntries() const;
    qint64 livePreviewLatestFrameIndex() const;
    int livePreviewWindowFrameCount() const;
    int livePreviewChannelCount() const;
    QStringList livePreviewChannelLabels() const;
    QVariantList livePreviewCurrentFrameValues() const;
    QVariantList livePreviewWindowPoints() const;
    int liveHeatmapFrameCount() const;
    int liveHeatmapChannelCount() const;
    double liveHeatmapValueMin() const;
    double liveHeatmapValueMax() const;
    QVariantList liveHeatmapCellValues() const;
    QString importedFilePath() const;
    qint64 importedFrameCount() const;
    int importedChannelCount() const;
    QString importedStatusText() const;
    QString importedLastError() const;
    bool importFilterEnabled() const;
    double importFilterCutoff() const;
    qint64 playbackCurrentFrameIndex() const;
    qint64 playbackLatestFrameIndex() const;
    int playbackWindowFrameCount() const;
    int playbackWindowChannelCount() const;
    QStringList playbackChannelLabels() const;
    QVariantList playbackCurrentFrameValues() const;
    QVariantList playbackWindowPoints() const;
    int playbackHeatmapFrameCount() const;
    int playbackHeatmapChannelCount() const;
    double playbackHeatmapValueMin() const;
    double playbackHeatmapValueMax() const;
    QVariantList playbackHeatmapCellValues() const;
    QVariantList displayChannelEntries() const;
    bool displayAnyChannelHidden() const;
    QString lastError() const;

    Q_INVOKABLE bool ensureDirectories();
    Q_INVOKABLE void reload();
    Q_INVOKABLE bool startLiveCapture();
    Q_INVOKABLE void stopLiveCapture();
    Q_INVOKABLE void setLiveRecordingEnabled(bool enabled);
    Q_INVOKABLE bool startNewLiveSession();
    Q_INVOKABLE bool exportLiveSessionSnapshot();
    Q_INVOKABLE bool importCurrentLiveSession();
    Q_INVOKABLE bool importLastExportedLiveSession();
    Q_INVOKABLE bool importRecentSession(const QString &path);
    Q_INVOKABLE void setDisplaySourceMode(const QString &mode);
    Q_INVOKABLE void setDisplayLayoutMode(const QString &mode);
    Q_INVOKABLE void setDisplayVisualizationMode(const QString &mode);
    Q_INVOKABLE void setDisplayRangeMode(const QString &mode);
    Q_INVOKABLE void setDisplayManualRangeMin(double value);
    Q_INVOKABLE void setDisplayManualRangeMax(double value);
    Q_INVOKABLE void captureDisplayRangeFromCurrentSource();
    Q_INVOKABLE void setTransportKind(const QString &kind);
    Q_INVOKABLE void setTransportHost(const QString &host);
    Q_INVOKABLE void setTransportPort(int port);
    Q_INVOKABLE void setTransportSerialEndpoint(const QString &endpoint);
    Q_INVOKABLE void setLivePreviewWindowFrameCount(int frameCount);
    Q_INVOKABLE bool importCsvFile(const QString &filePath);
    Q_INVOKABLE bool importCsvFileUrl(const QUrl &fileUrl);
    Q_INVOKABLE void clearImportedData();
    Q_INVOKABLE void setImportFilterEnabled(bool enabled);
    Q_INVOKABLE void setImportFilterCutoff(double cutoff);
    Q_INVOKABLE void setPlaybackCurrentFrameIndex(qint64 frameIndex);
    Q_INVOKABLE void stepPlaybackFrame(int delta);
    Q_INVOKABLE void setPlaybackWindowFrameCount(int frameCount);
    Q_INVOKABLE void setDisplayChannelVisible(int index, bool visible);
    Q_INVOKABLE void setAllDisplayChannelsVisible(bool visible);

signals:
    void directoriesChanged();
    void storageStatusChanged();
    void startupFlagsChanged();
    void themeChanged();
    void transportConfigChanged();
    void networkDiagnosticsChanged();
    void transportRuntimeChanged();
    void transportStatusChanged();
    void transportLastErrorChanged();
    void displaySourceModeChanged();
    void displayLayoutModeChanged();
    void displayVisualizationModeChanged();
    void displayRangeChanged();
    void liveSessionChanged();
    void recentSessionsChanged();
    void livePreviewChanged();
    void importedDataChanged();
    void importedStatusChanged();
    void importedLastErrorChanged();
    void importFilterChanged();
    void playbackChanged();
    void displayChannelsChanged();
    void lastErrorChanged();

private:
    bool importCsvFileInternal(const QString &pathOrUrl);
    QString normalizeImportPath(const QString &pathOrUrl, QString *errorMessage) const;
    void setLastError(const QString &error);
    void setStorageStatus(bool ready, const QString &message);
    void syncDisplayChannelCount();
    QVariantList buildDisplayChannelEntries() const;
    bool currentAutoDisplayRange(double *minValue, double *maxValue) const;
    void refreshRecentSessions();
    void connectTransportState();
    void disconnectTransportState();
    void connectImportedState();
    void disconnectImportedState();

    QString m_lastError;
    QString m_storageStatusText = QStringLiteral("Storage has not been checked yet.");
    bool m_storageReady = false;
    TransportSessionService *m_transportService = nullptr;
    TransportSessionState *m_transportState = nullptr;
    ImportedSessionService *m_importedSessionService = nullptr;
    ImportedSessionState *m_importedSessionState = nullptr;
    LiveTcpCaptureService *m_liveTcpCapture = nullptr;
    LiveSessionRecordingService *m_liveSessionRecording = nullptr;
    RecentSessionCatalogService *m_recentSessionCatalog = nullptr;
    ImportedSessionData *m_importedData = nullptr;
    ImportedPlaybackService *m_importedPlayback = nullptr;
    ChannelModel *m_displayChannelModel = nullptr;
    SignalFilterProcessor *m_importFilter = nullptr;
    QString m_displaySourceMode = QStringLiteral("imported");
    QString m_displayLayoutMode = QStringLiteral("compare");
    QString m_displayVisualizationMode = QStringLiteral("waveform");
    QString m_displayRangeMode = QStringLiteral("auto");
    double m_displayManualRangeMin = -1.0;
    double m_displayManualRangeMax = 1.0;
};

#endif // MOBILESESSIONFACADE_H
