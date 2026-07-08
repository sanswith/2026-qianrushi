#ifndef FRAMEPROCESSINGSERVICE_H
#define FRAMEPROCESSINGSERVICE_H

#include <QList>

#include "FrameRecord.h"

class SignalFilterProcessor;

class FrameProcessingService
{
public:
    static QList<FrameRecord> processForDisplay(const QList<FrameRecord> &frames,
                                                SignalFilterProcessor *filterProcessor);
};

#endif // FRAMEPROCESSINGSERVICE_H
