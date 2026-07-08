#include "ImportedSessionState.h"

ImportedSessionState::ImportedSessionState(QObject *parent)
    : QObject(parent)
{
}

QString ImportedSessionState::importedFilePath() const
{
    return m_importedFilePath;
}

qint64 ImportedSessionState::frameCount() const
{
    return m_frameCount;
}

int ImportedSessionState::channelCount() const
{
    return m_channelCount;
}

QString ImportedSessionState::statusText() const
{
    return m_statusText;
}

QString ImportedSessionState::lastError() const
{
    return m_lastError;
}

void ImportedSessionState::setImportedSummary(const QString &filePath,
                                              qint64 frameCount,
                                              int channelCount)
{
    if (m_importedFilePath == filePath &&
        m_frameCount == frameCount &&
        m_channelCount == channelCount) {
        return;
    }

    m_importedFilePath = filePath;
    m_frameCount = frameCount;
    m_channelCount = channelCount;
    emit metadataChanged();
}

void ImportedSessionState::clearImportedSummary()
{
    setImportedSummary(QString(), 0, 0);
}

void ImportedSessionState::setStatusText(const QString &statusText)
{
    if (m_statusText == statusText) {
        return;
    }

    m_statusText = statusText;
    emit statusTextChanged();
}

void ImportedSessionState::setLastError(const QString &lastError)
{
    if (m_lastError == lastError) {
        return;
    }

    m_lastError = lastError;
    emit lastErrorChanged();
}
