#ifndef LIVESESSIONRECORDINGSERVICE_H
#define LIVESESSIONRECORDINGSERVICE_H

#include <QList>
#include <QObject>
#include <QString>
#include <QtGlobal>

class SessionDataStore;

class LiveSessionRecordingService : public QObject
{
    Q_OBJECT

public:
    explicit LiveSessionRecordingService(QObject *parent = nullptr);

    bool recordingEnabled() const;
    void setRecordingEnabled(bool enabled);

    QString sessionFilePath() const;
    qint64 latestRecordedFrameIndex() const;
    qint64 recordedFrameCount() const;
    bool hasRecordedFrames() const;
    QString lastExportedFilePath() const;

    bool ensureSessionFile(QString *errorMessage = nullptr);
    bool flushCurrentSession(QString *errorMessage = nullptr);
    bool rebindSessionFile(QString *errorMessage = nullptr);
    bool startNewSession(QString *errorMessage = nullptr);
    bool exportCurrentSessionSnapshot(QString *exportedFilePath = nullptr,
                                      QString *errorMessage = nullptr);

public slots:
    void recordFrame(const QList<double> &values);

signals:
    void sessionChanged();
    void errorOccurred(const QString &message);
    void exportCompleted(const QString &filePath);

private:
    bool fail(const QString &message, QString *errorMessage = nullptr);
    QString buildNextExportPath() const;

    SessionDataStore *m_store = nullptr;
    bool m_recordingEnabled = true;
    QString m_lastExportedFilePath;
};

#endif // LIVESESSIONRECORDINGSERVICE_H
