#ifndef IMPORTEDPLAYBACKSERVICE_H
#define IMPORTEDPLAYBACKSERVICE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QtGlobal>

#include "FrameHeatmapSnapshot.h"
#include "FramePreviewSnapshot.h"

class ImportedSessionData;
class SignalFilterProcessor;

class ImportedPlaybackService : public QObject
{
    Q_OBJECT

public:
    explicit ImportedPlaybackService(QObject *parent = nullptr);

    void setImportedSessionData(ImportedSessionData *importedData);
    void setFilterProcessor(SignalFilterProcessor *filterProcessor);

    qint64 currentFrameIndex() const;
    int windowFrameCount() const;
    int windowChannelCount() const;
    qint64 latestFrameIndex() const;
    double previewValueMin() const;
    double previewValueMax() const;
    QStringList channelLabels() const;
    QVariantList currentFrameValues() const;
    QVariantList windowPoints() const;
    int heatmapFrameCount() const;
    int heatmapChannelCount() const;
    double heatmapValueMin() const;
    double heatmapValueMax() const;
    QVariantList heatmapCellValues() const;

public slots:
    void refresh();
    void setCurrentFrameIndex(qint64 frameIndex);
    void stepFrame(int delta);
    void setWindowFrameCount(int frameCount);

signals:
    void playbackChanged();

private:
    void rebuildSnapshot();

    ImportedSessionData *m_importedData = nullptr;
    SignalFilterProcessor *m_filterProcessor = nullptr;
    qint64 m_currentFrameIndex = -1;
    int m_windowFrameCount = 180;
    FramePreviewSnapshot m_snapshot;
    FrameHeatmapSnapshot m_heatmapSnapshot;
};

#endif // IMPORTEDPLAYBACKSERVICE_H
