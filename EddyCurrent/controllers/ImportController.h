#ifndef IMPORTCONTROLLER_H
#define IMPORTCONTROLLER_H

#include <QObject>
#include <QString>

#include "SignalFilterProcessor.h"

class ChannelModel;
class CScanWidget;
class ImportedSessionData;
class ImportedSessionService;
class RealTimePlotter;
class ViewStateController;

class ImportController : public QObject
{
    Q_OBJECT
public:
    explicit ImportController(QObject *parent = nullptr);

    void setDependencies(ImportedSessionData *importedData,
                         ViewStateController *viewState,
                         RealTimePlotter *plotter,
                         CScanWidget *cscan,
                         ChannelModel *channelModel);
    void setImportedSessionService(ImportedSessionService *service);

    bool importCsvFile(const QString &filePath);
    void setFilterEnabled(bool enabled);
    bool isFilterEnabled() const;
    void setFilterCutoff(double cutoffFrequency);
    double filterCutoff() const;
    SignalFilterProcessor &filterProcessor() { return m_filterProcessor; }
    bool refreshImportedView();

signals:
    void importSucceeded(const QString &filePath, qint64 frameCount, int channelCount);
    void errorOccurred(const QString &message);

private:
    ImportedSessionData *m_importedData = nullptr;
    ImportedSessionService *m_importedSessionService = nullptr;
    ViewStateController *m_viewState = nullptr;
    RealTimePlotter *m_plotter = nullptr;
    CScanWidget *m_cscan = nullptr;
    ChannelModel *m_channelModel = nullptr;
    SignalFilterProcessor m_filterProcessor;
};

#endif // IMPORTCONTROLLER_H
