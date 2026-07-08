#include "RecentSessionCatalogService.h"

#include "StoragePathManager.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <algorithm>

RecentSessionCatalogService::RecentSessionCatalogService(QObject *parent)
    : QObject(parent)
{
    refresh();
}

QVariantList RecentSessionCatalogService::entries() const
{
    return m_entries;
}

int RecentSessionCatalogService::maxEntries() const
{
    return m_maxEntries;
}

QString RecentSessionCatalogService::currentSessionFilePath() const
{
    return m_currentSessionFilePath;
}

QString RecentSessionCatalogService::lastExportedFilePath() const
{
    return m_lastExportedFilePath;
}

void RecentSessionCatalogService::setMaxEntries(int maxEntries)
{
    const int normalized = qBound(1, maxEntries, 100);
    if (m_maxEntries == normalized) {
        return;
    }

    m_maxEntries = normalized;
    refresh();
}

void RecentSessionCatalogService::setCurrentSessionFilePath(const QString &path)
{
    if (path.trimmed().isEmpty()) {
        m_currentSessionFilePath.clear();
        return;
    }

    m_currentSessionFilePath = QDir::fromNativeSeparators(QFileInfo(path).absoluteFilePath());
}

void RecentSessionCatalogService::setLastExportedFilePath(const QString &path)
{
    if (path.trimmed().isEmpty()) {
        m_lastExportedFilePath.clear();
        return;
    }

    m_lastExportedFilePath = QDir::fromNativeSeparators(QFileInfo(path).absoluteFilePath());
}

void RecentSessionCatalogService::refresh()
{
    QVariantList nextEntries;

    QDir csvDir(StoragePathManager::csvDirectory());
    QList<QFileInfo> files = csvDir.entryInfoList(
        QStringList{QStringLiteral("*.csv")},
        QDir::Files | QDir::Readable | QDir::NoSymLinks,
        QDir::Time);

    QSet<QString> seenPaths;
    for (const QFileInfo &info : files) {
        seenPaths.insert(QDir::fromNativeSeparators(info.absoluteFilePath()));
    }

    appendPinnedFile(&files, &seenPaths, m_currentSessionFilePath);
    appendPinnedFile(&files, &seenPaths, m_lastExportedFilePath);

    std::stable_sort(files.begin(), files.end(),
                     [this](const QFileInfo &left, const QFileInfo &right) {
                         const QString leftPath =
                             QDir::fromNativeSeparators(left.absoluteFilePath());
                         const QString rightPath =
                             QDir::fromNativeSeparators(right.absoluteFilePath());
                         const int leftPriority =
                             (leftPath == m_currentSessionFilePath ? 2 : 0) +
                             (leftPath == m_lastExportedFilePath ? 1 : 0);
                         const int rightPriority =
                             (rightPath == m_currentSessionFilePath ? 2 : 0) +
                             (rightPath == m_lastExportedFilePath ? 1 : 0);

                         if (leftPriority != rightPriority) {
                             return leftPriority > rightPriority;
                         }

                         return left.lastModified() > right.lastModified();
                     });

    const int count = qMin(m_maxEntries, files.size());
    for (int index = 0; index < count; ++index) {
        nextEntries.append(buildEntry(files.at(index)));
    }

    m_entries = nextEntries;
    emit entriesChanged();
}

QVariantMap RecentSessionCatalogService::buildEntry(const QFileInfo &info) const
{
    const QString absolutePath =
        QDir::fromNativeSeparators(info.absoluteFilePath());
    const bool isCurrentLiveSession = absolutePath == m_currentSessionFilePath;
    const bool isLastExportedSession = absolutePath == m_lastExportedFilePath;
    const QString kind = classifyKind(info);
    const QString kindLabel = classifyKindLabel(info);
    const QString modifiedLabel = formatTimestamp(info.lastModified());
    const QString sizeLabel = formatSize(info.size());

    QVariantMap entry;
    entry.insert(QStringLiteral("path"), absolutePath);
    entry.insert(QStringLiteral("fileName"), info.fileName());
    entry.insert(QStringLiteral("baseName"), info.completeBaseName());
    entry.insert(QStringLiteral("kind"), kind);
    entry.insert(QStringLiteral("kindLabel"), kindLabel);
    entry.insert(QStringLiteral("modifiedLabel"), modifiedLabel);
    entry.insert(QStringLiteral("sizeBytes"), info.size());
    entry.insert(QStringLiteral("sizeLabel"), sizeLabel);
    entry.insert(QStringLiteral("summaryLabel"),
                 QStringLiteral("%1 | %2 | %3")
                     .arg(kindLabel, modifiedLabel, sizeLabel));
    entry.insert(QStringLiteral("isCurrentLiveSession"), isCurrentLiveSession);
    entry.insert(QStringLiteral("isLastExportedSession"), isLastExportedSession);
    entry.insert(QStringLiteral("exists"), info.exists());
    return entry;
}

QString RecentSessionCatalogService::classifyKind(const QFileInfo &info) const
{
    const QString absolutePath =
        QDir::fromNativeSeparators(info.absoluteFilePath());
    if (absolutePath == m_currentSessionFilePath) {
        return QStringLiteral("live");
    }
    if (absolutePath == m_lastExportedFilePath) {
        return QStringLiteral("export");
    }

    const QString baseName = info.completeBaseName().toLower();
    if (baseName.contains(QStringLiteral("_export_"))) {
        return QStringLiteral("export");
    }
    if (baseName.startsWith(QStringLiteral("capture_"))) {
        return QStringLiteral("capture");
    }

    return QStringLiteral("session");
}

QString RecentSessionCatalogService::classifyKindLabel(const QFileInfo &info) const
{
    const QString kind = classifyKind(info);
    if (kind == QStringLiteral("live")) {
        return QStringLiteral("Current live session");
    }
    if (kind == QStringLiteral("export")) {
        return QStringLiteral("Exported snapshot");
    }
    if (kind == QStringLiteral("capture")) {
        return QStringLiteral("Captured session");
    }
    return QStringLiteral("CSV session");
}

QString RecentSessionCatalogService::formatSize(qint64 sizeBytes) const
{
    if (sizeBytes < 1024) {
        return QStringLiteral("%1 B").arg(sizeBytes);
    }

    const double kiloBytes = double(sizeBytes) / 1024.0;
    if (kiloBytes < 1024.0) {
        return QStringLiteral("%1 KB").arg(QString::number(kiloBytes, 'f', 1));
    }

    const double megaBytes = kiloBytes / 1024.0;
    return QStringLiteral("%1 MB").arg(QString::number(megaBytes, 'f', 1));
}

QString RecentSessionCatalogService::formatTimestamp(const QDateTime &timestamp) const
{
    return timestamp.isValid()
               ? timestamp.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
               : QStringLiteral("Unknown time");
}

void RecentSessionCatalogService::appendPinnedFile(QList<QFileInfo> *files,
                                                   QSet<QString> *seenPaths,
                                                   const QString &path) const
{
    if (!files || !seenPaths || path.trimmed().isEmpty()) {
        return;
    }

    const QString normalized = QDir::fromNativeSeparators(QFileInfo(path).absoluteFilePath());
    if (seenPaths->contains(normalized)) {
        return;
    }

    const QFileInfo info(normalized);
    if (!info.exists() || !info.isFile()) {
        return;
    }

    files->append(info);
    seenPaths->insert(normalized);
}
