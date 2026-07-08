#include "CsvFrameFileReader.h"

#include <QFile>
#include <QFileInfo>
#include <QStringList>
#include <QTextStream>
#include <QUrl>

namespace {

bool isContentUri(const QString &pathOrUrl)
{
    const QUrl url(pathOrUrl);
    return url.isValid()
        && url.scheme().compare(QStringLiteral("content"), Qt::CaseInsensitive) == 0;
}

QString displayNameForSource(const QString &pathOrUrl)
{
    const QUrl url(pathOrUrl);
    if (url.isValid() && !url.scheme().isEmpty()) {
        if (url.isLocalFile()) {
            return QFileInfo(url.toLocalFile()).fileName();
        }

        const QString fileName = QFileInfo(url.path()).fileName();
        if (!fileName.isEmpty()) {
            return fileName;
        }
    }

    return QFileInfo(pathOrUrl).fileName();
}

QList<double> parseCsvLineValues(const QString &line, bool *ok)
{
    QList<double> values;
    const QStringList parts = line.split(',', Qt::SkipEmptyParts);
    bool allOk = true;
    for (const QString &part : parts) {
        const QString token = part.trimmed();
        if (token.isEmpty()) {
            continue;
        }

        bool valueOk = false;
        const double value = token.toDouble(&valueOk);
        if (!valueOk) {
            allOk = false;
            break;
        }
        values.append(value);
    }

    if (ok) {
        *ok = allOk;
    }
    return values;
}

} // namespace

bool CsvFrameFileReader::loadAllFrames(const QString &filePath,
                                       QList<FrameRecord> *frames,
                                       QString *errorMessage)
{
    if (!frames) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("No target buffer was provided for CSV import.");
        }
        return false;
    }

    frames->clear();

    QFile source(filePath);
    if (!isContentUri(filePath) && !source.exists()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("The selected CSV file does not exist.");
        }
        return false;
    }
    if (!source.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Failed to open CSV file: %1")
                                .arg(displayNameForSource(filePath));
        }
        return false;
    }

    QTextStream stream(&source);
    int lineNumber = 0;
    bool skippedHeader = false;
    qint64 frameIndex = 0;
    while (!stream.atEnd()) {
        const QString rawLine = stream.readLine();
        ++lineNumber;
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) {
            continue;
        }

        bool parseOk = false;
        const QList<double> values = parseCsvLineValues(line, &parseOk);
        if (!parseOk) {
            if (!skippedHeader && frames->isEmpty()) {
                skippedHeader = true;
                continue;
            }
            if (errorMessage) {
                *errorMessage = QStringLiteral("CSV line %1 contains non-numeric content.")
                                    .arg(lineNumber);
            }
            frames->clear();
            return false;
        }

        if (values.isEmpty()) {
            continue;
        }

        FrameRecord frame;
        frame.index = frameIndex++;
        frame.timestampMs = 0;
        frame.values = values;
        frames->append(frame);
    }

    if (frames->isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("The CSV file does not contain usable channel data.");
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

QList<FrameRecord> CsvFrameFileReader::readRange(const QString &filePath,
                                                 qint64 startIndex,
                                                 qint64 endIndex)
{
    QList<FrameRecord> result;
    if (filePath.isEmpty() || startIndex > endIndex) {
        return result;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return result;
    }

    QTextStream stream(&file);
    qint64 logicalIndex = 0;
    while (!stream.atEnd()) {
        const QString line = stream.readLine().trimmed();
        if (line.isEmpty()) {
            continue;
        }

        const qint64 index = logicalIndex++;
        if (index < startIndex || index > endIndex) {
            continue;
        }

        bool parseOk = false;
        const QList<double> values = parseCsvLineValues(line, &parseOk);
        if (!parseOk || values.isEmpty()) {
            continue;
        }

        FrameRecord frame;
        frame.index = index;
        frame.timestampMs = 0;
        frame.values = values;
        result.append(frame);
    }

    return result;
}
