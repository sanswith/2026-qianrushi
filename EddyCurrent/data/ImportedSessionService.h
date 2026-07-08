#ifndef IMPORTEDSESSIONSERVICE_H
#define IMPORTEDSESSIONSERVICE_H

#include <QObject>
#include <QString>
#include <QtGlobal>

class ImportedSessionState;

class ImportedSessionService : public QObject
{
    Q_OBJECT

public:
    explicit ImportedSessionService(QObject *parent = nullptr);

    ImportedSessionState *state() const;

    void markImportSucceeded(const QString &filePath, qint64 frameCount, int channelCount);
    void markImportedCleared();
    void setImportError(const QString &message);

private:
    QString emptyStatus() const;
    QString readyStatus(qint64 frameCount, int channelCount) const;

    ImportedSessionState *m_state = nullptr;
};

#endif // IMPORTEDSESSIONSERVICE_H
