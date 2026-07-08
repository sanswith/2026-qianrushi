#ifndef FRAMEPREVIEWSERVICE_H
#define FRAMEPREVIEWSERVICE_H

#include <QList>

#include "FrameHeatmapSnapshot.h"
#include "FramePreviewSnapshot.h"
#include "FrameRecord.h"

class SignalFilterProcessor;

struct FrameDisplaySnapshot
{
    FramePreviewSnapshot preview;
    FrameHeatmapSnapshot heatmap;
};

class FramePreviewService
{
public:
    static FrameDisplaySnapshot buildDisplaySnapshot(const QList<FrameRecord> &rawFrames,
                                                     SignalFilterProcessor *filterProcessor);
};

#endif // FRAMEPREVIEWSERVICE_H
