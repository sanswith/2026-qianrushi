#ifndef IMPORTEDSESSIONSTATE_H
#define IMPORTEDSESSIONSTATE_H

#include <QObject>
#include <QString>
#include <QtGlobal>

class ImportedSessionState : public QObject
{
    Q_OBJECT

public:
    explicit ImportedSessionState(QObject *parent = nullptr);

    QString importedFilePath() const;
    qint64 frameCount() const;
    int channelCount() const;
    QString statusText() const;
    QString lastError() const;

    void setImportedSummary(const QString &filePath, qint64 frameCount, int channelCount);
    void clearImportedSummary();
    void setStatusText(const QString &statusText);
    void setLastError(const QString &lastError);

signals:
    void metadataChanged();
    void statusTextChanged();
    void lastErrorChanged();

private:
    QString m_importedFilePath;
    qint64 m_frameCount = 0;
    int m_channelCount = 0;
    QString m_statusText;
    QString m_lastError;
};

#endif // IMPORTEDSESSIONSTATE_H
