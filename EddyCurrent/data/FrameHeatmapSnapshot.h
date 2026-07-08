#ifndef FRAMEHEATMAPSNAPSHOT_H
#define FRAMEHEATMAPSNAPSHOT_H

#include <QVariantList>
#include <QtGlobal>

struct FrameHeatmapSnapshot
{
    qint64 latestFrameIndex = -1;
    qint64 startFrameIndex = -1;
    qint64 endFrameIndex = -1;
    int frameCount = 0;
    int channelCount = 0;
    double valueMin = 0.0;
    double valueMax = 1.0;
    QVariantList cellValues;
};

#endif // FRAMEHEATMAPSNAPSHOT_H
