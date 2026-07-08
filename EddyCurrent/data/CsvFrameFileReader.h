#ifndef CSVFRAMEFILEREADER_H
#define CSVFRAMEFILEREADER_H

#include <QList>
#include <QString>

#include "FrameRecord.h"

class CsvFrameFileReader
{
public:
    static bool loadAllFrames(const QString &filePath,
                              QList<FrameRecord> *frames,
                              QString *errorMessage = nullptr);

    static QList<FrameRecord> readRange(const QString &filePath,
                                        qint64 startIndex,
                                        qint64 endIndex);
};

#endif // CSVFRAMEFILEREADER_H