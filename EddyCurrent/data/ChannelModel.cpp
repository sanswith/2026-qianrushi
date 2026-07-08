// ChannelModel.cpp
#include "ChannelModel.h"

ChannelModel::ChannelModel(QObject *parent)
    : QObject(parent)
{
}

// ---------------------------------------------------------------------------
// Static helper — identical formula to RealTimePlotter::createNewSeries()
// ---------------------------------------------------------------------------
QColor ChannelModel::colorForIndex(int index)
{
    QColor color;
    color.setHsv((index * 41) % 360, 150, 210);
    return color;
}

// ---------------------------------------------------------------------------
// Mutation
// ---------------------------------------------------------------------------

void ChannelModel::ensureChannelCount(int count)
{
    if (count <= m_channels.size()) return;

    const int oldSize = m_channels.size();
    m_channels.resize(count);
    for (int i = oldSize; i < count; ++i) {
        m_channels[i].visible = true;
        m_channels[i].color   = colorForIndex(i);
    }

    emit channelCountChanged(count);
}

void ChannelModel::setChannelVisible(int index, bool visible)
{
    if (index < 0 || index >= m_channels.size()) return;
    if (m_channels[index].visible == visible) return;
    m_channels[index].visible = visible;
    emit channelVisibilityChanged(index, visible);
}

void ChannelModel::setAllVisible(bool visible)
{
    for (int i = 0; i < m_channels.size(); ++i) {
        if (m_channels[i].visible != visible) {
            m_channels[i].visible = visible;
            emit channelVisibilityChanged(i, visible);
        }
    }
}

void ChannelModel::reset()
{
    m_channels.clear();
    emit channelsReset();
    emit channelCountChanged(0);
}

// ---------------------------------------------------------------------------
// Query
// ---------------------------------------------------------------------------

int ChannelModel::channelCount() const
{
    return m_channels.size();
}

bool ChannelModel::isChannelVisible(int index) const
{
    if (index < 0 || index >= m_channels.size()) return false;
    return m_channels[index].visible;
}

QColor ChannelModel::channelColor(int index) const
{
    if (index < 0 || index >= m_channels.size()) return QColor("#64748b");
    return m_channels[index].color;
}

QList<bool> ChannelModel::allVisibility() const
{
    QList<bool> result;
    result.reserve(m_channels.size());
    for (const Channel &ch : m_channels) result.append(ch.visible);
    return result;
}

QList<QColor> ChannelModel::allColors() const
{
    QList<QColor> result;
    result.reserve(m_channels.size());
    for (const Channel &ch : m_channels) result.append(ch.color);
    return result;
}
