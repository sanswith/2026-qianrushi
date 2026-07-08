#include "LiveSessionRecordingService.h"

#include "SessionDataStore.h"
#include "StoragePathManager.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>

LiveSessionRecordingService::LiveSessionRecordingService(QObject *parent)
    : QObject(parent)
    , m_store(new SessionDataStore(this))
{
    if (m_store) {
        m_store->setMemoryLimit(100000);
    }
}

bool LiveSessionRecordingService::recordingEnabled() const
{
    return m_recordingEnabled;
}

void LiveSessionRecordingService::setRecordingEnabled(bool enabled)
{
    if (m_recordingEnabled == enabled) {
        return;
    }

    m_recordingEnabled = enabled;
    emit sessionChanged();
}

QString LiveSessionRecordingService::sessionFilePath() const
{
    return m_store ? m_store->sessionFilePath() : QString();
}

qint64 LiveSessionRecordingService::latestRecordedFrameIndex() const
{
    return m_store ? m_store->latestFrameIndex() : -1;
}

qint64 LiveSessionRecordingService::recordedFrameCount() const
{
    const qint64 latestIndex = latestRecordedFrameIndex();
    return latestIndex >= 0 ? latestIndex + 1 : 0;
}

bool LiveSessionRecordingService::hasRecordedFrames() const
{
    return latestRecordedFrameIndex() >= 0;
}

QString LiveSessionRecordingService::lastExportedFilePath() const
{
    return m_lastExportedFilePath;
}

bool LiveSessionRecordingService::ensureSessionFile(QString *errorMessage)
{
    if (!m_store) {
        return fail(QStringLiteral("The live session store is not available."), errorMessage);
    }

    const QString previousPath = m_store->sessionFilePath();
    if (!m_store->ensureSessionFile()) {
        return fail(QStringLiteral("Failed to prepare the live session CSV file."), errorMessage);
    }

    if (previousPath != m_store->sessionFilePath()) {
        emit sessionChanged();
    }

    return true;
}

bool LiveSessionRecordingService::flushCurrentSession(QString *errorMessage)
{
    if (!m_store) {
        return fail(QStringLiteral("The live session store is not available."), errorMessage);
    }

    if (!m_store->flushToDisk()) {
        return fail(QStringLiteral("Failed to flush the live session CSV file to disk."),
                    errorMessage);
    }

    return true;
}

bool LiveSessionRecordingService::rebindSessionFile(QString *errorMessage)
{
    if (!m_store) {
        return fail(QStringLiteral("The live session store is not available."), errorMessage);
    }

    if (!m_store->rebindSessionFile()) {
        return fail(QStringLiteral("Failed to rebind the live session CSV file."), errorMessage);
    }

    emit sessionChanged();
    return true;
}

bool LiveSessionRecordingService::startNewSession(QString *errorMessage)
{
    if (!m_store) {
        return fail(QStringLiteral("The live session store is not available."), errorMessage);
    }

    if (!m_store->startNewCaptureSession()) {
        return fail(QStringLiteral("Failed to create a new live session CSV file."), errorMessage);
    }

    m_lastExportedFilePath.clear();
    emit sessionChanged();
    return true;
}

bool LiveSessionRecordingService::exportCurrentSessionSnapshot(QString *exportedFilePath,
                                                              QString *errorMessage)
{
    if (!m_store) {
        return fail(QStringLiteral("The live session store is not available."), errorMessage);
    }

    const qint64 latestIndex = m_store->latestFrameIndex();
    if (latestIndex < 0) {
        return fail(QStringLiteral("No live session data is available to export."), errorMessage);
    }

    QString directoryError;
    if (!StoragePathManager::ensureCsvDirectory(&directoryError)) {
        return fail(directoryError, errorMessage);
    }

    const QString exportPath = buildNextExportPath();
    if (exportPath.isEmpty()) {
        return fail(QStringLiteral("Failed to allocate a CSV export path for the live session."),
                    errorMessage);
    }

    if (!m_store->exportRangeToCsv(0, latestIndex, exportPath)) {
        return fail(QStringLiteral("Failed to export the live session CSV snapshot."), errorMessage);
    }

    m_lastExportedFilePath = exportPath;
    if (exportedFilePath) {
        *exportedFilePath = exportPath;
    }

    emit sessionChanged();
    emit exportCompleted(exportPath);
    return true;
}

void LiveSessionRecordingService::recordFrame(const QList<double> &values)
{
    if (!m_recordingEnabled || values.isEmpty() || !m_store) {
        return;
    }

    const qint64 previousLatestIndex = m_store->latestFrameIndex();
    const QString previousPath = m_store->sessionFilePath();

    m_store->appendFrame(values);

    if (previousLatestIndex != m_store->latestFrameIndex() ||
        previousPath != m_store->sessionFilePath()) {
        emit sessionChanged();
    }

    if (m_store->sessionFilePath().isEmpty()) {
        emit errorOccurred(
            QStringLiteral("Live frames are buffered in memory because the session CSV file is unavailable."));
    }
}

bool LiveSessionRecordingService::fail(const QString &message, QString *errorMessage)
{
    if (errorMessage) {
        *errorMessage = message;
    }
    emit errorOccurred(message);
    return false;
}

QString LiveSessionRecordingService::buildNextExportPath() const
{
    QDir csvDir(StoragePathManager::csvDirectory());
    const QFileInfo sessionInfo(sessionFilePath());
    const QString baseName = sessionInfo.completeBaseName().isEmpty()
                                 ? QStringLiteral("capture")
                                 : sessionInfo.completeBaseName();
    const QString stamp =
        QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));

    QString filePath = csvDir.filePath(
        QStringLiteral("%1_export_%2.csv").arg(baseName, stamp));
    int suffix = 1;
    while (QFileInfo::exists(filePath)) {
        filePath = csvDir.filePath(
            QStringLiteral("%1_export_%2_%3.csv").arg(baseName, stamp).arg(suffix++));
    }

    return filePath;
}
