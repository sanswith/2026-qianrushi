#ifndef IFRAMESOURCE_H
#define IFRAMESOURCE_H

#include <QList>

#include "FrameRecord.h"

class IFrameSource
{
public:
    virtual ~IFrameSource() = default;

    virtual qint64 latestFrameIndex() const = 0;
    virtual QList<FrameRecord> readRange(qint64 startIndex, qint64 endIndex) const = 0;
};

#endif // IFRAMESOURCE_H