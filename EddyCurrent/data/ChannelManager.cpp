// ChannelManager.cpp
#include "ChannelManager.h"

ChannelManager::ChannelManager(QObject *parent)
    : QObject(parent)
{
}

void ChannelManager::ensureChannelCount(int count)
{
    if (count <= m_channelVisible.size()) return;

    int oldSize = m_channelVisible.size();
    m_channelVisible.resize(count);
    for (int i = oldSize; i < count; ++i) {
        m_channelVisible[i] = true;
    }

    emit channelCountChanged(count);
}

int ChannelManager::channelCount() const
{
    return m_channelVisible.size();
}

bool ChannelManager::isChannelVisible(int index) const
{
    if (index < 0 || index >= m_channelVisible.size()) return false;
    return m_channelVisible[index];
}

void ChannelManager::setChannelVisible(int index, bool visible)
{
    if (index < 0 || index >= m_channelVisible.size()) return;
    if (m_channelVisible[index] == visible) return;

    m_channelVisible[index] = visible;
    emit channelVisibilityChanged(index, visible);
}

void ChannelManager::setAllVisible(bool visible)
{
    bool changed = false;
    for (int i = 0; i < m_channelVisible.size(); ++i) {
        if (m_channelVisible[i] != visible) {
            m_channelVisible[i] = visible;
            emit channelVisibilityChanged(i, visible);
            changed = true;
        }
    }

    if (changed) {
        emit channelCountChanged(m_channelVisible.size());
    }
}

void ChannelManager::reset()
{
    m_channelVisible.clear();
    emit channelsReset();
    emit channelCountChanged(0);
}
