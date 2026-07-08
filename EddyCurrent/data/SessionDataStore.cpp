#include "SessionDataStore.h"

#include "CsvFrameFileReader.h"

#include "StoragePathManager.h"

#include <algorithm>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSet>
#include <QTextStream>

SessionDataStore::SessionDataStore(QObject *parent)
    : QObject(parent)
{
    ensureSessionFile();
}

SessionDataStore::~SessionDataStore()
{
    flushPendingWrites();
    if (m_sessionFile.isOpen()) {
        m_sessionFile.close();
    }
}

bool SessionDataStore::ensureSessionFile()
{
    if (!m_sessionFilePath.isEmpty() && m_sessionFile.isOpen()) return true;

    if (!m_sessionFilePath.isEmpty() && !m_sessionFile.isOpen()) {
        m_sessionFile.setFileName(m_sessionFilePath);
        if (!m_sessionFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
            return false;
        }
        m_sessionStream.setDevice(&m_sessionFile);
        return true;
    }

    QString errorMessage;
    if (!StoragePathManager::ensureCsvDirectory(&errorMessage)) {
        return false;
    }

    QDir dir(StoragePathManager::csvDirectory());
    const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmm");
    QString fileName = QString("capture_%1.csv").arg(stamp);
    QString filePath = dir.filePath(fileName);
    int suffix = 1;
    while (QFile::exists(filePath)) {
        fileName = QString("capture_%1_%2.csv").arg(stamp).arg(suffix++);
        filePath = dir.filePath(fileName);
    }
    m_sessionFilePath = filePath;

    m_sessionFile.setFileName(m_sessionFilePath);
    if (!m_sessionFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
        m_sessionFilePath.clear();
        return false;
    }

    m_sessionStream.setDevice(&m_sessionFile);

    return true;
}

bool SessionDataStore::flushToDisk()
{
    flushPendingWrites();

    if (!m_pendingLines.isEmpty()) {
        return false;
    }

    if (!m_sessionFilePath.isEmpty() && !m_sessionFile.isOpen()) {
        return ensureSessionFile();
    }

    if (m_sessionFile.isOpen()) {
        m_sessionStream.flush();
        return m_sessionFile.flush();
    }

    return true;
}

bool SessionDataStore::rebindSessionFile()
{
    flushPendingWrites();
    if (m_sessionFile.isOpen()) {
        m_sessionFile.close();
    }
    m_sessionStream.setDevice(nullptr);
    m_sessionFile.setFileName(QString());
    m_sessionFilePath.clear();
    return ensureSessionFile();
}

bool SessionDataStore::startNewCaptureSession()
{
    resetSession();
    return ensureSessionFile();
}

qint64 SessionDataStore::appendFrame(const QList<double> &values)
{
    FrameRecord frame;
    frame.index = m_nextFrameIndex++;
    frame.timestampMs = QDateTime::currentMSecsSinceEpoch();
    frame.values = values;

    cacheCaptureFrame(frame);

    if (!ensureSessionFile()) {
        return frame.index;
    }

    QString line;
    line.reserve(frame.values.size() * 12);
    for (int i = 0; i < frame.values.size(); ++i) {
        if (i > 0) line += ',';
        line += QString::number(frame.values[i], 'g', 12);
    }
    m_pendingLines.append(line);
    if (m_pendingLines.size() >= 128) {
        flushPendingWrites();
    }

    return frame.index;
}

QList<FrameRecord> SessionDataStore::readRange(qint64 startIndex, qint64 endIndex) const
{
    QList<FrameRecord> result;
    if (startIndex > endIndex) return result;

    QSet<qint64> found;
    auto it = m_memoryFrames.lowerBound(startIndex);
    auto end = m_memoryFrames.upperBound(endIndex);
    while (it != end) {
        result.append(it.value());
        found.insert(it.key());
        ++it;
    }

    const qint64 expectedCount = endIndex - startIndex + 1;
    if (found.size() < expectedCount && !m_sessionFilePath.isEmpty()) {
        const QList<FrameRecord> csvFrames = readRangeFromCsv(m_sessionFilePath, startIndex, endIndex);
        for (const FrameRecord &frame : csvFrames) {
            if (!found.contains(frame.index)) {
                result.append(frame);
                found.insert(frame.index);
            }
        }
    }

    std::sort(result.begin(), result.end(), [](const FrameRecord &a, const FrameRecord &b) {
        return a.index < b.index;
    });
    return result;
}

bool SessionDataStore::exportRangeToCsv(qint64 startIndex, qint64 endIndex, const QString &filePath) const
{
    if (filePath.isEmpty() || startIndex > endIndex) return false;

    const_cast<SessionDataStore *>(this)->flushPendingWrites();

    const qint64 readStart = qMax<qint64>(0, startIndex);
    const QList<FrameRecord> frames = readRange(readStart, endIndex);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return false;
    }

    QTextStream stream(&file);
    for (const FrameRecord &frame : frames) {
        for (int ch = 0; ch < frame.values.size(); ++ch) {
            if (ch > 0) {
                stream << ",";
            }
            stream << QString::number(frame.values[ch], 'g', 12);
        }
        stream << "\n";
    }

    return stream.status() == QTextStream::Ok;
}

qint64 SessionDataStore::latestFrameIndex() const
{
    return m_nextFrameIndex - 1;
}

qint64 SessionDataStore::nextFrameIndex() const
{
    return m_nextFrameIndex;
}

QString SessionDataStore::sessionFilePath() const
{
    return m_sessionFilePath;
}

void SessionDataStore::setMemoryLimit(int maxFrames)
{
    m_memoryLimitFrames = qMax(1000, maxFrames);
    while (m_memoryFrames.size() > m_memoryLimitFrames) {
        m_memoryFrames.erase(m_memoryFrames.begin());
    }
}

void SessionDataStore::resetSession()
{
    flushPendingWrites();
    if (m_sessionFile.isOpen()) {
        m_sessionFile.close();
    }
    m_sessionStream.setDevice(nullptr);
    m_sessionFile.setFileName(QString());
    m_sessionFilePath.clear();
    m_nextFrameIndex = 0;
    m_memoryFrames.clear();
    m_pendingLines.clear();
}

QList<FrameRecord> SessionDataStore::readRangeFromCsv(const QString &filePath, qint64 startIndex, qint64 endIndex) const
{
    if (filePath.isEmpty()) return {};

    const_cast<SessionDataStore *>(this)->flushPendingWrites();

    return CsvFrameFileReader::readRange(filePath, startIndex, endIndex);
}

void SessionDataStore::cacheCaptureFrame(const FrameRecord &frame)
{
    m_memoryFrames.insert(frame.index, frame);
    while (m_memoryFrames.size() > m_memoryLimitFrames) {
        m_memoryFrames.erase(m_memoryFrames.begin());
    }
}

void SessionDataStore::flushPendingWrites()
{
    if (m_pendingLines.isEmpty()) {
        return;
    }

    if (!ensureSessionFile()) {
        return;
    }

    for (const QString &line : m_pendingLines) {
        m_sessionStream << line << '\n';
    }
    m_sessionStream.flush();
    m_sessionFile.flush();
    m_pendingLines.clear();
}
