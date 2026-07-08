#include "FrameProcessingService.h"

#include "SignalFilterProcessor.h"
#include "detect_pattern.h"

QList<FrameRecord> FrameProcessingService::processForDisplay(const QList<FrameRecord> &frames,
                                                             SignalFilterProcessor *filterProcessor)
{
    QList<FrameRecord> processedFrames = frames;

    if (processedFrames.isEmpty()) {
        return processedFrames;
    }

    if (!filterProcessor || !filterProcessor->isEnabled()) {
        return processedFrames;
    }

    const int frameCount = processedFrames.size();
    const int channelCount = processedFrames.first().values.size();

    if (frameCount < DetectPattern::minimumPointCount()) {
        return processedFrames;
    }

    if (channelCount < DetectPattern::requiredChannelCount()) {
        return processedFrames;
    }

    for (const FrameRecord &frame : processedFrames) {
        if (frame.values.size() != channelCount) {
            return processedFrames;
        }
    }

    QVector<QVector<double>> dataCN(channelCount, QVector<double>(frameCount, 0.0));
    for (int t = 0; t < frameCount; ++t) {
        const auto &values = processedFrames[t].values;
        for (int ch = 0; ch < channelCount; ++ch) {
            dataCN[ch][t] = values[ch];
        }
    }

    constexpr int forwardDirection = 1;
    constexpr int minInterval = 3;
    constexpr int maxInterval = 80;

    const QVector<QVector<double>> outputCN =
        DetectPattern::runCN(dataCN, forwardDirection, minInterval, maxInterval);

    if (outputCN.size() != channelCount) {
        return processedFrames;
    }

    for (int ch = 0; ch < channelCount; ++ch) {
        if (outputCN[ch].size() != frameCount) {
            return processedFrames;
        }
    }

    for (int t = 0; t < frameCount; ++t) {
        for (int ch = 0; ch < channelCount; ++ch) {
            processedFrames[t].values[ch] = outputCN[ch][t];
        }
    }

    return processedFrames;
}
