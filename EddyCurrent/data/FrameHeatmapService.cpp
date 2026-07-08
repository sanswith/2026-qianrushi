#include "FrameHeatmapService.h"

#include <QtGlobal>

FrameHeatmapSnapshot FrameHeatmapService::buildSnapshot(const QList<FrameRecord> &displayFrames)
{
    FrameHeatmapSnapshot snapshot;

    if (displayFrames.isEmpty()) {
        return snapshot;
    }

    snapshot.latestFrameIndex = displayFrames.constLast().index;
    snapshot.startFrameIndex = displayFrames.constFirst().index;
    snapshot.endFrameIndex = displayFrames.constLast().index;
    snapshot.frameCount = displayFrames.size();

    bool hasValue = false;
    for (const FrameRecord &frame : displayFrames) {
        snapshot.channelCount = qMax(snapshot.channelCount, frame.values.size());
        for (double value : frame.values) {
            if (!hasValue) {
                snapshot.valueMin = value;
                snapshot.valueMax = value;
                hasValue = true;
            } else {
                snapshot.valueMin = qMin(snapshot.valueMin, value);
                snapshot.valueMax = qMax(snapshot.valueMax, value);
            }
        }
    }

    if (!hasValue || snapshot.channelCount <= 0) {
        snapshot = FrameHeatmapSnapshot();
        return snapshot;
    }

    if (qAbs(snapshot.valueMax - snapshot.valueMin) < 0.0001) {
        snapshot.valueMin -= 1.0;
        snapshot.valueMax += 1.0;
    }

    snapshot.cellValues.reserve(snapshot.frameCount * snapshot.channelCount);
    for (const FrameRecord &frame : displayFrames) {
        for (int channel = 0; channel < snapshot.channelCount; ++channel) {
            const double value =
                channel < frame.values.size() ? frame.values.at(channel) : snapshot.valueMin;
            snapshot.cellValues.append(value);
        }
    }

    return snapshot;
}
