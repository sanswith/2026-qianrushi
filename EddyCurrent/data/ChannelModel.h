// ChannelModel.h
#ifndef CHANNELMODEL_H
#define CHANNELMODEL_H

#include <QColor>
#include <QList>
#include <QObject>
#include <QVector>

// Single source of truth for channel metadata: count, visibility, and color.
//
// Color generation uses the same HSV formula as RealTimePlotter so that
// checkbox colours in the UI always match the chart lines without requiring
// a back-reference to the plotter.
//
// This class replaces the separate ChannelManager + ad-hoc color queries
// that were scattered across MainWindow and RealTimePlotter.
class ChannelModel : public QObject
{
    Q_OBJECT
public:
    explicit ChannelModel(QObject *parent = nullptr);

    // Grow the channel list to at least 'count' entries (never shrinks).
    void ensureChannelCount(int count);

    int  channelCount()                    const;
    bool isChannelVisible(int index)       const;
    QColor channelColor(int index)         const;

    QList<bool>   allVisibility()          const;
    QList<QColor> allColors()              const;

    void setChannelVisible(int index, bool visible);
    void setAllVisible(bool visible);
    void reset();

signals:
    void channelCountChanged(int count);
    void channelVisibilityChanged(int index, bool visible);
    void channelsReset();

private:
    // Same HSV formula used by RealTimePlotter::createNewSeries()
    static QColor colorForIndex(int index);

    struct Channel {
        bool   visible = true;
        QColor color;
    };

    QVector<Channel> m_channels;
};

#endif // CHANNELMODEL_H
