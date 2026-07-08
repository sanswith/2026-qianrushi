#include "StoragePathManager.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace {
constexpr auto kCsvDirKey = "storage/csvDirectory";
constexpr auto kImageDirKey = "storage/imageDirectory";
constexpr auto kStartupAdaptiveWindowKey = "features/startupAdaptiveWindowEnabled";
constexpr auto kStartupAutoCalibrationKey = "features/startupAutoCalibrationEnabled";
constexpr auto kStartupFilterKey = "features/startupFilterEnabled";
constexpr auto kThemeModeKey = "appearance/themeMode";
constexpr auto kCurveLineWidthKey = "appearance/curveLineWidth";
constexpr auto kHighQualityRenderingKey = "appearance/highQualityRenderingPreferred";
constexpr auto kRefreshRateFpsKey = "appearance/refreshRateFps";

QString fallbackAppDataRoot()
{
    QString root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (root.isEmpty()) {
        root = QDir::currentPath() + QStringLiteral("/drawLineData");
    }
    return QDir::fromNativeSeparators(root);
}

QString readSettingOrDefault(const char *key, const QString &defaultValue)
{
    QSettings settings;
    const QString raw = settings.value(QLatin1String(key), defaultValue).toString().trimmed();
    return raw.isEmpty() ? defaultValue : QDir::fromNativeSeparators(QDir(raw).absolutePath());
}

void writeSetting(const char *key, const QString &path)
{
    QSettings settings;
    settings.setValue(QLatin1String(key), QDir::fromNativeSeparators(QDir(path).absolutePath()));
    settings.sync();
}

bool readBoolSettingOrDefault(const char *key, bool defaultValue)
{
    QSettings settings;
    return settings.value(QLatin1String(key), defaultValue).toBool();
}

void writeBoolSetting(const char *key, bool value)
{
    QSettings settings;
    settings.setValue(QLatin1String(key), value);
    settings.sync();
}
}

QString StoragePathManager::defaultStorageRootDirectory()
{
    return fallbackAppDataRoot();
}

QString StoragePathManager::defaultCsvDirectory()
{
    return QDir(defaultStorageRootDirectory()).filePath(QStringLiteral("captures"));
}

QString StoragePathManager::defaultImageDirectory()
{
    return QDir(defaultStorageRootDirectory()).filePath(QStringLiteral("images"));
}

QString StoragePathManager::csvDirectory()
{
    return readSettingOrDefault(kCsvDirKey, defaultCsvDirectory());
}

QString StoragePathManager::imageDirectory()
{
    return readSettingOrDefault(kImageDirKey, defaultImageDirectory());
}

bool StoragePathManager::startupAdaptiveWindowEnabled()
{
    return readBoolSettingOrDefault(kStartupAdaptiveWindowKey, false);
}

bool StoragePathManager::startupAutoCalibrationEnabled()
{
    return readBoolSettingOrDefault(kStartupAutoCalibrationKey, false);
}

bool StoragePathManager::startupFilterEnabled()
{
    return readBoolSettingOrDefault(kStartupFilterKey, false);
}

QString StoragePathManager::themeMode()
{
    QSettings settings;
    return settings.value(QLatin1String(kThemeModeKey), QStringLiteral("light")).toString().trimmed().toLower();
}

qreal StoragePathManager::curveLineWidth()
{
    QSettings settings;
    return settings.value(QLatin1String(kCurveLineWidthKey), 1.056).toReal();
}

bool StoragePathManager::highQualityRenderingPreferred()
{
    return readBoolSettingOrDefault(kHighQualityRenderingKey, true);
}

int StoragePathManager::refreshRateFps()
{
    QSettings settings;
    return settings.value(QLatin1String(kRefreshRateFpsKey), 20).toInt();
}

void StoragePathManager::setCsvDirectory(const QString &path)
{
    writeSetting(kCsvDirKey, normalizedDirectory(path.isEmpty() ? defaultCsvDirectory() : path));
}

void StoragePathManager::setImageDirectory(const QString &path)
{
    writeSetting(kImageDirKey, normalizedDirectory(path.isEmpty() ? defaultImageDirectory() : path));
}

void StoragePathManager::setStartupAdaptiveWindowEnabled(bool enabled)
{
    writeBoolSetting(kStartupAdaptiveWindowKey, enabled);
}

void StoragePathManager::setStartupAutoCalibrationEnabled(bool enabled)
{
    writeBoolSetting(kStartupAutoCalibrationKey, enabled);
}

void StoragePathManager::setStartupFilterEnabled(bool enabled)
{
    writeBoolSetting(kStartupFilterKey, enabled);
}

void StoragePathManager::setThemeMode(const QString &themeMode)
{
    QSettings settings;
    settings.setValue(QLatin1String(kThemeModeKey), themeMode.trimmed().toLower());
    settings.sync();
}

void StoragePathManager::setCurveLineWidth(qreal width)
{
    QSettings settings;
    settings.setValue(QLatin1String(kCurveLineWidthKey), width);
    settings.sync();
}

void StoragePathManager::setHighQualityRenderingPreferred(bool enabled)
{
    writeBoolSetting(kHighQualityRenderingKey, enabled);
}

void StoragePathManager::setRefreshRateFps(int fps)
{
    QSettings settings;
    settings.setValue(QLatin1String(kRefreshRateFpsKey), qBound(10, fps, 60));
    settings.sync();
}

bool StoragePathManager::ensureCsvDirectory(QString *errorMessage)
{
    return ensureDirectory(csvDirectory(), QStringLiteral("CSV data directory"), errorMessage);
}

bool StoragePathManager::ensureImageDirectory(QString *errorMessage)
{
    return ensureDirectory(imageDirectory(), QStringLiteral("image directory"), errorMessage);
}

bool StoragePathManager::ensureAllDirectories(QString *errorMessage)
{
    QString error;
    if (!ensureCsvDirectory(&error)) {
        if (errorMessage) {
            *errorMessage = error;
        }
        return false;
    }
    if (!ensureImageDirectory(&error)) {
        if (errorMessage) {
            *errorMessage = error;
        }
        return false;
    }
    return true;
}

QString StoragePathManager::normalizedDirectory(const QString &path)
{
    return QDir::fromNativeSeparators(QDir(path).absolutePath());
}

bool StoragePathManager::ensureDirectory(const QString &path,
                                         const QString &displayName,
                                         QString *errorMessage)
{
    const QString normalized = normalizedDirectory(path);
    QDir dir(normalized);
    if (!dir.exists()) {
        if (!QDir().mkpath(normalized)) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Failed to create %1: %2").arg(displayName, normalized);
            }
            return false;
        }
    }

    QFileInfo info(normalized);
    if (!info.exists() || !info.isDir()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("%1 is not a valid directory: %2").arg(displayName, normalized);
        }
        return false;
    }

    return true;
}
