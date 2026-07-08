#include "ImportedSessionData.h"

#include "CsvFrameFileReader.h"

#include <algorithm>

ImportedSessionData::ImportedSessionData(QObject *parent)
    : QObject(parent)
{
}

bool ImportedSessionData::importCsvFile(const QString &filePath, QString *errorMessage)
{
    QList<FrameRecord> importedFrames;
    if (!CsvFrameFileReader::loadAllFrames(filePath, &importedFrames, errorMessage)) {
        return false;
    }

    clear();
    m_importedFilePath = filePath;

    for (const FrameRecord &frame : importedFrames) {
        m_frames.insert(frame.index, frame);
        m_maxChannelCount = qMax(m_maxChannelCount, frame.values.size());
        m_nextFrameIndex = qMax(m_nextFrameIndex, frame.index + 1);
    }

    return true;
}

void ImportedSessionData::clear()
{
    m_importedFilePath.clear();
    m_nextFrameIndex = 0;
    m_maxChannelCount = 0;
    m_frames.clear();
}

QString ImportedSessionData::importedFilePath() const
{
    return m_importedFilePath;
}

int ImportedSessionData::maxChannelCount() const
{
    return m_maxChannelCount;
}

qint64 ImportedSessionData::frameCount() const
{
    return m_frames.size();
}

qint64 ImportedSessionData::latestFrameIndex() const
{
    return m_nextFrameIndex - 1;
}

QList<FrameRecord> ImportedSessionData::readRange(qint64 startIndex, qint64 endIndex) const
{
    QList<FrameRecord> result;
    if (startIndex > endIndex) {
        return result;
    }

    auto it = m_frames.lowerBound(startIndex);
    auto end = m_frames.upperBound(endIndex);
    while (it != end) {
        result.append(it.value());
        ++it;
    }

    if (result.isEmpty() && !m_importedFilePath.isEmpty()) {
        result = CsvFrameFileReader::readRange(m_importedFilePath, startIndex, endIndex);
    }

    return result;
}
