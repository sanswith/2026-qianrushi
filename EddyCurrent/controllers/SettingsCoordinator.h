#ifndef SETTINGSCOORDINATOR_H
#define SETTINGSCOORDINATOR_H

#include <QObject>
#include <QString>

class SettingsPanel;
class StorageSettingsController;
class QWidget;

class SettingsCoordinator : public QObject
{
    Q_OBJECT
public:
    explicit SettingsCoordinator(QObject *parent = nullptr);

    void setDependencies(SettingsPanel *settingsPanel,
                         StorageSettingsController *storageSettingsController,
                         QWidget *dialogParent);

    void applyStoredPathsToUi();
    bool validateStoragePaths(QString *errorMessage = nullptr) const;
    void openCsvDirectoryDialog();
    void openImageDirectoryDialog();
    bool savePaths(QString *errorMessage = nullptr, QString *sessionFilePath = nullptr);
    bool hasUnsavedChanges() const;
    void updateDirtyState();
    void discardUnsavedChanges();

signals:
    void pathsSaved(const QString &csvPath,
                    const QString &imagePath,
                    const QString &sessionFilePath);
    void unsavedChangesChanged(bool hasUnsavedChanges);

private:
    void setUnsavedChanges(bool hasUnsavedChanges);

    SettingsPanel *m_settingsPanel = nullptr;
    StorageSettingsController *m_storageSettingsController = nullptr;
    QWidget *m_dialogParent = nullptr;
    QString m_lastAppliedCsvPath;
    QString m_lastAppliedImagePath;
    bool m_lastAppliedStartupAdaptiveWindowEnabled = false;
    bool m_lastAppliedStartupAutoCalibrationEnabled = false;
    bool m_lastAppliedStartupFilterEnabled = false;
    bool m_lastAppliedHighQualityRenderingPreferred = true;
    qreal m_lastAppliedCurveLineWidth = 1.056;
    int m_lastAppliedRefreshRateFps = 20;
    bool m_hasUnsavedChanges = false;
};

#endif // SETTINGSCOORDINATOR_H