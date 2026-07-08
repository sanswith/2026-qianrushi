#ifndef FRAMEPREVIEWSNAPSHOT_H
#define FRAMEPREVIEWSNAPSHOT_H

#include <QStringList>
#include <QVariantList>
#include <QtGlobal>

struct FramePreviewSnapshot
{
    qint64 latestFrameIndex = -1;
    int windowChannelCount = 0;
    double valueMin = -1.0;
    double valueMax = 1.0;
    QStringList channelLabels;
    QVariantList currentFrameValues;
    QVariantList windowPoints;
};

#endif // FRAMEPREVIEWSNAPSHOT_H
