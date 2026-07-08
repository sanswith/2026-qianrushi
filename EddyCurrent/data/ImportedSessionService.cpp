#include "ImportedSessionService.h"

#include "ImportedSessionState.h"

ImportedSessionService::ImportedSessionService(QObject *parent)
    : QObject(parent)
    , m_state(new ImportedSessionState(this))
{
    if (m_state) {
        m_state->setStatusText(emptyStatus());
    }
}

ImportedSessionState *ImportedSessionService::state() const
{
    return m_state;
}

void ImportedSessionService::markImportSucceeded(const QString &filePath,
                                                 qint64 frameCount,
                                                 int channelCount)
{
    if (!m_state) {
        return;
    }

    m_state->setImportedSummary(filePath, frameCount, channelCount);
    m_state->setLastError(QString());
    m_state->setStatusText(readyStatus(frameCount, channelCount));
}

void ImportedSessionService::markImportedCleared()
{
    if (!m_state) {
        return;
    }

    m_state->clearImportedSummary();
    m_state->setLastError(QString());
    m_state->setStatusText(emptyStatus());
}

void ImportedSessionService::setImportError(const QString &message)
{
    if (!m_state) {
        return;
    }

    m_state->setLastError(message);
    if (!message.trimmed().isEmpty()) {
        m_state->setStatusText(message);
    }
}

QString ImportedSessionService::emptyStatus() const
{
    return QStringLiteral("No imported CSV loaded.");
}

QString ImportedSessionService::readyStatus(qint64 frameCount, int channelCount) const
{
    return QStringLiteral("Imported CSV ready. Frames %1, channels %2.")
        .arg(frameCount)
        .arg(channelCount);
}
