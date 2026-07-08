#ifndef FRAMEHEATMAPSERVICE_H
#define FRAMEHEATMAPSERVICE_H

#include <QList>

#include "FrameHeatmapSnapshot.h"
#include "FrameRecord.h"

class FrameHeatmapService
{
public:
    static FrameHeatmapSnapshot buildSnapshot(const QList<FrameRecord> &displayFrames);
};

#endif // FRAMEHEATMAPSERVICE_H
