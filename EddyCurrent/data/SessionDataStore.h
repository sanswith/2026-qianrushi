#ifndef SESSIONDATASTORE_H
#define SESSIONDATASTORE_H

#include <QObject>
#include <QFile>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QTextStream>

#include "FrameRecord.h"
#include "IFrameSource.h"

class SessionDataStore : public QObject, public IFrameSource
{
    Q_OBJECT
public:
    explicit SessionDataStore(QObject *parent = nullptr);
    ~SessionDataStore() override;

    bool ensureSessionFile();
    bool flushToDisk();
    bool rebindSessionFile();
    bool startNewCaptureSession();
    qint64 appendFrame(const QList<double> &values);
    QList<FrameRecord> readRange(qint64 startIndex, qint64 endIndex) const override;
    bool exportRangeToCsv(qint64 startIndex, qint64 endIndex, const QString &filePath) const;

    qint64 latestFrameIndex() const override;
    qint64 nextFrameIndex() const;
    QString sessionFilePath() const;

    void setMemoryLimit(int maxFrames);

private:
    void resetSession();
    QList<FrameRecord> readRangeFromCsv(const QString &filePath, qint64 startIndex, qint64 endIndex) const;
    void cacheCaptureFrame(const FrameRecord &frame);
    void flushPendingWrites();

    QString m_sessionFilePath;
    qint64 m_nextFrameIndex = 0;
    int m_memoryLimitFrames = 100000;
    QMap<qint64, FrameRecord> m_memoryFrames;
    QFile m_sessionFile;
    QTextStream m_sessionStream;
    QStringList m_pendingLines;
};

#endif // SESSIONDATASTORE_H
