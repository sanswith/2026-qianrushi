#ifndef IMPORTEDSESSIONDATA_H
#define IMPORTEDSESSIONDATA_H

#include <QObject>
#include <QMap>
#include <QString>

#include "IFrameSource.h"

class ImportedSessionData : public QObject, public IFrameSource
{
    Q_OBJECT
public:
    explicit ImportedSessionData(QObject *parent = nullptr);

    bool importCsvFile(const QString &filePath, QString *errorMessage = nullptr);
    void clear();

    QString importedFilePath() const;
    int maxChannelCount() const;
    qint64 frameCount() const;

    qint64 latestFrameIndex() const override;
    QList<FrameRecord> readRange(qint64 startIndex, qint64 endIndex) const override;

private:
    QString m_importedFilePath;
    qint64 m_nextFrameIndex = 0;
    int m_maxChannelCount = 0;
    QMap<qint64, FrameRecord> m_frames;
};

#endif // IMPORTEDSESSIONDATA_H
