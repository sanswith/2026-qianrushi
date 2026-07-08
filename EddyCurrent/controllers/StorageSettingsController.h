#ifndef STORAGESETTINGSCONTROLLER_H
#define STORAGESETTINGSCONTROLLER_H

#include <QObject>
#include <QString>

class SessionDataStore;

class StorageSettingsController : public QObject
{
    Q_OBJECT
public:
    explicit StorageSettingsController(QObject *parent = nullptr);

    void setSessionStore(SessionDataStore *sessionStore);

    QString csvDirectory() const;
    QString imageDirectory() const;

    bool validateStoragePaths(QString *errorMessage = nullptr) const;
    bool savePaths(const QString &csvPath,
                   const QString &imagePath,
                   QString *errorMessage = nullptr,
                   QString *sessionFilePath = nullptr);

signals:
    void pathsChanged(const QString &csvPath,
                      const QString &imagePath,
                      const QString &sessionFilePath);

private:
    SessionDataStore *m_sessionStore = nullptr;
};

#endif // STORAGESETTINGSCONTROLLER_H