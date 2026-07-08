#include "StorageSettingsController.h"

#include "SessionDataStore.h"
#include "StoragePathManager.h"

StorageSettingsController::StorageSettingsController(QObject *parent)
    : QObject(parent)
{
}

void StorageSettingsController::setSessionStore(SessionDataStore *sessionStore)
{
    m_sessionStore = sessionStore;
}

QString StorageSettingsController::csvDirectory() const
{
    return StoragePathManager::csvDirectory();
}

QString StorageSettingsController::imageDirectory() const
{
    return StoragePathManager::imageDirectory();
}

bool StorageSettingsController::validateStoragePaths(QString *errorMessage) const
{
    QString error;
    const bool ok = StoragePathManager::ensureAllDirectories(&error);
    if (ok && m_sessionStore && m_sessionStore->sessionFilePath().isEmpty()) {
        if (!m_sessionStore->rebindSessionFile()) {
            error = QStringLiteral("CSV 数据目录可用，但无法创建新的采集文件，请重新设置路径。");
        }
    }

    if (!errorMessage) {
        return ok && error.isEmpty();
    }

    *errorMessage = error;
    return ok && error.isEmpty();
}

bool StorageSettingsController::savePaths(const QString &csvPath,
                                          const QString &imagePath,
                                          QString *errorMessage,
                                          QString *sessionFilePath)
{
    StoragePathManager::setCsvDirectory(csvPath);
    StoragePathManager::setImageDirectory(imagePath);

    QString error;
    if (!validateStoragePaths(&error)) {
        if (errorMessage) {
            *errorMessage = error;
        }
        return false;
    }

    QString currentSessionFilePath;
    if (m_sessionStore) {
        m_sessionStore->rebindSessionFile();
        currentSessionFilePath = m_sessionStore->sessionFilePath();
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    if (sessionFilePath) {
        *sessionFilePath = currentSessionFilePath;
    }

    emit pathsChanged(csvDirectory(), imageDirectory(), currentSessionFilePath);
    return true;
}