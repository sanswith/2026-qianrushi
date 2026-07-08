#include "SettingsCoordinator.h"

#include "SettingsPanel.h"
#include "StoragePathManager.h"
#include "StorageSettingsController.h"

#include <QFileDialog>
#include <QtMath>
#include <QWidget>

SettingsCoordinator::SettingsCoordinator(QObject *parent)
    : QObject(parent)
{
}

void SettingsCoordinator::setDependencies(SettingsPanel *settingsPanel,
                                          StorageSettingsController *storageSettingsController,
                                          QWidget *dialogParent)
{
    m_settingsPanel = settingsPanel;
    m_storageSettingsController = storageSettingsController;
    m_dialogParent = dialogParent;

    if (m_settingsPanel) {
        connect(m_settingsPanel, &SettingsPanel::pathsEdited,
                this, &SettingsCoordinator::updateDirtyState);
    }
}

void SettingsCoordinator::applyStoredPathsToUi()
{
    if (!m_settingsPanel) {
        return;
    }

    const QString csvPath = m_storageSettingsController
        ? m_storageSettingsController->csvDirectory()
        : StoragePathManager::csvDirectory();
    const QString imagePath = m_storageSettingsController
        ? m_storageSettingsController->imageDirectory()
        : StoragePathManager::imageDirectory();
    const bool startupAdaptiveWindowEnabled = StoragePathManager::startupAdaptiveWindowEnabled();
    const bool startupAutoCalibrationEnabled = StoragePathManager::startupAutoCalibrationEnabled();
    const bool startupFilterEnabled = StoragePathManager::startupFilterEnabled();
    const bool highQualityRenderingPreferred = StoragePathManager::highQualityRenderingPreferred();
    m_settingsPanel->setPaths(csvPath, imagePath);
    m_settingsPanel->setStartupOptions(startupAdaptiveWindowEnabled,
                                       startupAutoCalibrationEnabled,
                                       startupFilterEnabled);
    const qreal lineWidth = StoragePathManager::curveLineWidth();
    m_settingsPanel->setCurveLineWidth(lineWidth);
    m_settingsPanel->setHighQualityRenderingPreferred(highQualityRenderingPreferred);
    const int refreshRateFps = StoragePathManager::refreshRateFps();
    m_settingsPanel->setRefreshRateFps(refreshRateFps);
    m_lastAppliedCsvPath = csvPath.trimmed();
    m_lastAppliedImagePath = imagePath.trimmed();
    m_lastAppliedStartupAdaptiveWindowEnabled = startupAdaptiveWindowEnabled;
    m_lastAppliedStartupAutoCalibrationEnabled = startupAutoCalibrationEnabled;
    m_lastAppliedStartupFilterEnabled = startupFilterEnabled;
    m_lastAppliedHighQualityRenderingPreferred = highQualityRenderingPreferred;
    m_lastAppliedRefreshRateFps = refreshRateFps;
    m_lastAppliedCurveLineWidth = lineWidth;
    setUnsavedChanges(false);
}

bool SettingsCoordinator::validateStoragePaths(QString *errorMessage) const
{
    return m_storageSettingsController
        ? m_storageSettingsController->validateStoragePaths(errorMessage)
        : StoragePathManager::ensureAllDirectories(errorMessage);
}

void SettingsCoordinator::openCsvDirectoryDialog()
{
    if (!m_settingsPanel) {
        return;
    }

    const QString dir = QFileDialog::getExistingDirectory(
        m_dialogParent,
        QStringLiteral("选择 CSV 数据目录"),
        m_settingsPanel->csvPath().isEmpty()
            ? (m_storageSettingsController ? m_storageSettingsController->csvDirectory()
                                           : StoragePathManager::csvDirectory())
            : m_settingsPanel->csvPath());
    if (!dir.isEmpty()) {
        m_settingsPanel->setPaths(dir, m_settingsPanel->imagePath());
        m_settingsPanel->clearNotice();
        updateDirtyState();
    }
}

void SettingsCoordinator::openImageDirectoryDialog()
{
    if (!m_settingsPanel) {
        return;
    }

    const QString dir = QFileDialog::getExistingDirectory(
        m_dialogParent,
        QStringLiteral("选择图像保存目录"),
        m_settingsPanel->imagePath().isEmpty()
            ? (m_storageSettingsController ? m_storageSettingsController->imageDirectory()
                                           : StoragePathManager::imageDirectory())
            : m_settingsPanel->imagePath());
    if (!dir.isEmpty()) {
        m_settingsPanel->setPaths(m_settingsPanel->csvPath(), dir);
        m_settingsPanel->clearNotice();
        updateDirtyState();
    }
}

bool SettingsCoordinator::savePaths(QString *errorMessage, QString *sessionFilePath)
{
    if (!m_settingsPanel || !m_storageSettingsController) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("设置协调器尚未完成依赖注入。");
        }
        return false;
    }

    const QString csvPath = m_settingsPanel->csvPath();
    const QString imagePath = m_settingsPanel->imagePath();
    const bool ok = m_storageSettingsController->savePaths(
        csvPath, imagePath, errorMessage, sessionFilePath);
    if (ok) {
        m_lastAppliedCsvPath = csvPath.trimmed();
        m_lastAppliedImagePath = imagePath.trimmed();
        setUnsavedChanges(false);
        emit pathsSaved(csvPath, imagePath, sessionFilePath ? *sessionFilePath : QString());
    }
    return ok;
}

bool SettingsCoordinator::hasUnsavedChanges() const
{
    return m_hasUnsavedChanges;
}

void SettingsCoordinator::updateDirtyState()
{
    if (!m_settingsPanel) {
        setUnsavedChanges(false);
        return;
    }

    const bool changed = m_settingsPanel->csvPath().trimmed() != m_lastAppliedCsvPath
                      || m_settingsPanel->imagePath().trimmed() != m_lastAppliedImagePath
                      || m_settingsPanel->startupAdaptiveWindowEnabled() != m_lastAppliedStartupAdaptiveWindowEnabled
                      || m_settingsPanel->startupAutoCalibrationEnabled() != m_lastAppliedStartupAutoCalibrationEnabled
                      || m_settingsPanel->startupFilterEnabled() != m_lastAppliedStartupFilterEnabled
                      || m_settingsPanel->highQualityRenderingPreferred() != m_lastAppliedHighQualityRenderingPreferred
                      || !qFuzzyCompare(m_settingsPanel->curveLineWidth(), m_lastAppliedCurveLineWidth)
                      || m_settingsPanel->refreshRateFps() != m_lastAppliedRefreshRateFps;
    setUnsavedChanges(changed);
}

void SettingsCoordinator::discardUnsavedChanges()
{
    if (!m_settingsPanel) {
        setUnsavedChanges(false);
        return;
    }

    m_settingsPanel->setPaths(m_lastAppliedCsvPath, m_lastAppliedImagePath);
    m_settingsPanel->setStartupOptions(m_lastAppliedStartupAdaptiveWindowEnabled,
                                       m_lastAppliedStartupAutoCalibrationEnabled,
                                       m_lastAppliedStartupFilterEnabled);
    m_settingsPanel->setHighQualityRenderingPreferred(m_lastAppliedHighQualityRenderingPreferred);
    m_settingsPanel->setRefreshRateFps(m_lastAppliedRefreshRateFps);
    m_settingsPanel->setCurveLineWidth(m_lastAppliedCurveLineWidth);
    setUnsavedChanges(false);
}

void SettingsCoordinator::setUnsavedChanges(bool hasUnsavedChanges)
{
    if (m_hasUnsavedChanges == hasUnsavedChanges) {
        return;
    }

    m_hasUnsavedChanges = hasUnsavedChanges;
    emit unsavedChangesChanged(m_hasUnsavedChanges);
}