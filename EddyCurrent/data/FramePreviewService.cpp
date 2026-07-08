#include "FramePreviewService.h"

#include <QVariant>
#include <QVariantMap>

#include "FrameHeatmapService.h"
#include "FrameProcessingService.h"
#include "SignalFilterProcessor.h"

namespace {

FramePreviewSnapshot buildPreviewSnapshot(const QList<FrameRecord> &displayFrames)
{
    FramePreviewSnapshot snapshot;
    if (displayFrames.isEmpty()) {
        return snapshot;
    }

    snapshot.latestFrameIndex = displayFrames.constLast().index;

    for (const FrameRecord &frame : displayFrames) {
        snapshot.windowChannelCount = qMax(snapshot.windowChannelCount, frame.values.size());
    }

    if (snapshot.windowChannelCount <= 0) {
        snapshot.latestFrameIndex = -1;
        return snapshot;
    }

    snapshot.channelLabels.reserve(snapshot.windowChannelCount);
    for (int channel = 0; channel < snapshot.windowChannelCount; ++channel) {
        snapshot.channelLabels.append(QStringLiteral("CH %1").arg(channel + 1));
    }

    const FrameRecord &currentFrame = displayFrames.constLast();
    snapshot.currentFrameValues.reserve(snapshot.windowChannelCount);
    for (int channel = 0; channel < snapshot.windowChannelCount; ++channel) {
        const double value =
            channel < currentFrame.values.size() ? currentFrame.values[channel] : 0.0;
        snapshot.currentFrameValues.append(value);
    }

    bool hasValueRange = false;
    snapshot.windowPoints.reserve(displayFrames.size());
    for (const FrameRecord &frame : displayFrames) {
        QVariantList values;
        values.reserve(snapshot.windowChannelCount);
        for (int channel = 0; channel < snapshot.windowChannelCount; ++channel) {
            const double value =
                channel < frame.values.size() ? frame.values[channel] : 0.0;
            values.append(value);

            if (!hasValueRange) {
                snapshot.valueMin = value;
                snapshot.valueMax = value;
                hasValueRange = true;
            } else {
                snapshot.valueMin = qMin(snapshot.valueMin, value);
                snapshot.valueMax = qMax(snapshot.valueMax, value);
            }
        }

        QVariantMap point;
        point.insert(QStringLiteral("frameIndex"), frame.index);
        point.insert(QStringLiteral("timestampMs"), frame.timestampMs);
        point.insert(QStringLiteral("values"), values);
        snapshot.windowPoints.append(point);
    }

    if (!hasValueRange) {
        snapshot.valueMin = -1.0;
        snapshot.valueMax = 1.0;
    } else if (qAbs(snapshot.valueMax - snapshot.valueMin) < 0.0001) {
        snapshot.valueMin -= 1.0;
        snapshot.valueMax += 1.0;
    }

    return snapshot;
}

} // namespace

FrameDisplaySnapshot FramePreviewService::buildDisplaySnapshot(
    const QList<FrameRecord> &rawFrames,
    SignalFilterProcessor *filterProcessor)
{
    FrameDisplaySnapshot snapshot;

    const QList<FrameRecord> displayFrames =
        FrameProcessingService::processForDisplay(rawFrames, filterProcessor);
    snapshot.preview = buildPreviewSnapshot(displayFrames);
    snapshot.heatmap = FrameHeatmapService::buildSnapshot(displayFrames);
    return snapshot;
}
