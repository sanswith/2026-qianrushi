#ifndef RECENTSESSIONCATALOGSERVICE_H
#define RECENTSESSIONCATALOGSERVICE_H

#include <QDateTime>
#include <QFileInfo>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QVariantMap>
#include <QVariantList>

class RecentSessionCatalogService : public QObject
{
    Q_OBJECT

public:
    explicit RecentSessionCatalogService(QObject *parent = nullptr);

    QVariantList entries() const;
    int maxEntries() const;
    QString currentSessionFilePath() const;
    QString lastExportedFilePath() const;

    void setMaxEntries(int maxEntries);
    void setCurrentSessionFilePath(const QString &path);
    void setLastExportedFilePath(const QString &path);

public slots:
    void refresh();

signals:
    void entriesChanged();

private:
    QVariantMap buildEntry(const QFileInfo &info) const;
    QString classifyKind(const QFileInfo &info) const;
    QString classifyKindLabel(const QFileInfo &info) const;
    QString formatSize(qint64 sizeBytes) const;
    QString formatTimestamp(const QDateTime &timestamp) const;
    void appendPinnedFile(QList<QFileInfo> *files,
                          QSet<QString> *seenPaths,
                          const QString &path) const;

    QVariantList m_entries;
    int m_maxEntries = 12;
    QString m_currentSessionFilePath;
    QString m_lastExportedFilePath;
};

#endif // RECENTSESSIONCATALOGSERVICE_H
