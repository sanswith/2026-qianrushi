// ChannelManager.h
#ifndef CHANNELMANAGER_H
#define CHANNELMANAGER_H

#include <QObject>
#include <QVector>

class ChannelManager : public QObject {
    Q_OBJECT
public:
    explicit ChannelManager(QObject *parent = nullptr);

    void ensureChannelCount(int count);
    int channelCount() const;

    bool isChannelVisible(int index) const;
    void setChannelVisible(int index, bool visible);
    void setAllVisible(bool visible);
    void reset();

signals:
    void channelCountChanged(int count);
    void channelVisibilityChanged(int index, bool visible);
    void channelsReset();

private:
    QVector<bool> m_channelVisible;
};

#endif // CHANNELMANAGER_H
