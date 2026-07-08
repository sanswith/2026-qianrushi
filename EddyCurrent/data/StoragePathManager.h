#ifndef STORAGEPATHMANAGER_H
#define STORAGEPATHMANAGER_H

#include <QString>

class StoragePathManager
{
public:
    static QString defaultStorageRootDirectory();
    static QString defaultCsvDirectory();
    static QString defaultImageDirectory();

    static QString csvDirectory();
    static QString imageDirectory();
    static bool startupAdaptiveWindowEnabled();
    static bool startupAutoCalibrationEnabled();
    static bool startupFilterEnabled();
    static QString themeMode();
    static qreal curveLineWidth();
    static bool highQualityRenderingPreferred();
    static int refreshRateFps();

    static void setCsvDirectory(const QString &path);
    static void setImageDirectory(const QString &path);
    static void setStartupAdaptiveWindowEnabled(bool enabled);
    static void setStartupAutoCalibrationEnabled(bool enabled);
    static void setStartupFilterEnabled(bool enabled);
    static void setThemeMode(const QString &themeMode);
    static void setCurveLineWidth(qreal width);
    static void setHighQualityRenderingPreferred(bool enabled);
    static void setRefreshRateFps(int fps);

    static bool ensureCsvDirectory(QString *errorMessage = nullptr);
    static bool ensureImageDirectory(QString *errorMessage = nullptr);
    static bool ensureAllDirectories(QString *errorMessage = nullptr);

private:
    static QString normalizedDirectory(const QString &path);
    static bool ensureDirectory(const QString &path,
                                const QString &displayName,
                                QString *errorMessage = nullptr);
};

#endif // STORAGEPATHMANAGER_H
