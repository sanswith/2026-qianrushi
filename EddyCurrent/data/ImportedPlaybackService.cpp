#include "ImportedPlaybackService.h"

#include <QList>

#include "FramePreviewService.h"
#include "FrameRecord.h"
#include "ImportedSessionData.h"
#include "SignalFilterProcessor.h"

namespace {
constexpr int kDefaultWindowFrameCount = 180;
constexpr int kMinWindowFrameCount = 20;
constexpr int kMaxWindowFrameCount = 600;
}

ImportedPlaybackService::ImportedPlaybackService(QObject *parent)
    : QObject(parent)
{
    m_windowFrameCount = kDefaultWindowFrameCount;
}

void ImportedPlaybackService::setImportedSessionData(ImportedSessionData *importedData)
{
    if (m_importedData == importedData) {
        return;
    }

    m_importedData = importedData;
    refresh();
}

void ImportedPlaybackService::setFilterProcessor(SignalFilterProcessor *filterProcessor)
{
    if (m_filterProcessor == filterProcessor) {
        return;
    }

    m_filterProcessor = filterProcessor;
    refresh();
}

qint64 ImportedPlaybackService::currentFrameIndex() const
{
    return m_currentFrameIndex;
}

int ImportedPlaybackService::windowFrameCount() const
{
    return m_windowFrameCount;
}

int ImportedPlaybackService::windowChannelCount() const
{
    return m_snapshot.windowChannelCount;
}

qint64 ImportedPlaybackService::latestFrameIndex() const
{
    return m_snapshot.latestFrameIndex;
}

double ImportedPlaybackService::previewValueMin() const
{
    return m_snapshot.valueMin;
}

double ImportedPlaybackService::previewValueMax() const
{
    return m_snapshot.valueMax;
}

QStringList ImportedPlaybackService::channelLabels() const
{
    return m_snapshot.channelLabels;
}

QVariantList ImportedPlaybackService::currentFrameValues() const
{
    return m_snapshot.currentFrameValues;
}

QVariantList ImportedPlaybackService::windowPoints() const
{
    return m_snapshot.windowPoints;
}

int ImportedPlaybackService::heatmapFrameCount() const
{
    return m_heatmapSnapshot.frameCount;
}

int ImportedPlaybackService::heatmapChannelCount() const
{
    return m_heatmapSnapshot.channelCount;
}

double ImportedPlaybackService::heatmapValueMin() const
{
    return m_heatmapSnapshot.valueMin;
}

double ImportedPlaybackService::heatmapValueMax() const
{
    return m_heatmapSnapshot.valueMax;
}

QVariantList ImportedPlaybackService::heatmapCellValues() const
{
    return m_heatmapSnapshot.cellValues;
}

void ImportedPlaybackService::refresh()
{
    rebuildSnapshot();
    emit playbackChanged();
}

void ImportedPlaybackService::setCurrentFrameIndex(qint64 frameIndex)
{
    if (!m_importedData) {
        return;
    }

    const qint64 latest = m_importedData->latestFrameIndex();
    if (latest < 0) {
        if (m_currentFrameIndex == -1) {
            return;
        }
        m_currentFrameIndex = -1;
        refresh();
        return;
    }

    const qint64 normalized = qBound<qint64>(0, frameIndex, latest);
    if (m_currentFrameIndex == normalized) {
        return;
    }

    m_currentFrameIndex = normalized;
    refresh();
}

void ImportedPlaybackService::stepFrame(int delta)
{
    if (!m_importedData) {
        return;
    }

    const qint64 baseIndex =
        m_currentFrameIndex >= 0 ? m_currentFrameIndex : m_importedData->latestFrameIndex();
    setCurrentFrameIndex(baseIndex + delta);
}

void ImportedPlaybackService::setWindowFrameCount(int frameCount)
{
    const int normalized = qBound(kMinWindowFrameCount, frameCount, kMaxWindowFrameCount);
    if (m_windowFrameCount == normalized) {
        return;
    }

    m_windowFrameCount = normalized;
    refresh();
}

void ImportedPlaybackService::rebuildSnapshot()
{
    m_snapshot = FramePreviewSnapshot();
    m_heatmapSnapshot = FrameHeatmapSnapshot();

    if (!m_importedData) {
        m_currentFrameIndex = -1;
        return;
    }

    const qint64 latestFrameIndex = m_importedData->latestFrameIndex();
    if (latestFrameIndex < 0) {
        m_currentFrameIndex = -1;
        return;
    }

    if (m_currentFrameIndex < 0 || m_currentFrameIndex > latestFrameIndex) {
        m_currentFrameIndex = latestFrameIndex;
    }

    const qint64 readEnd = m_currentFrameIndex;
    const qint64 readStart = qMax<qint64>(0, readEnd - m_windowFrameCount + 1);
    const QList<FrameRecord> rawFrames = m_importedData->readRange(readStart, readEnd);
    const FrameDisplaySnapshot displaySnapshot =
        FramePreviewService::buildDisplaySnapshot(rawFrames, m_filterProcessor);
    m_snapshot = displaySnapshot.preview;
    m_heatmapSnapshot = displaySnapshot.heatmap;
}
