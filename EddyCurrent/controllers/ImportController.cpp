#include "ImportController.h"

#include "CScanWidget.h"
#include "ChannelModel.h"
#include "ImportedSessionData.h"
#include "ImportedSessionService.h"
#include "RealTimePlotter.h"
#include "ViewStateController.h"

ImportController::ImportController(QObject *parent)
    : QObject(parent)
{
}

void ImportController::setDependencies(ImportedSessionData *importedData,
                                       ViewStateController *viewState,
                                       RealTimePlotter *plotter,
                                       CScanWidget *cscan,
                                       ChannelModel *channelModel)
{
    m_importedData = importedData;
    m_viewState = viewState;
    m_plotter = plotter;
    m_cscan = cscan;
    m_channelModel = channelModel;
}

void ImportController::setImportedSessionService(ImportedSessionService *service)
{
    m_importedSessionService = service;
}

void ImportController::setFilterEnabled(bool enabled)
{
    m_filterProcessor.setEnabled(enabled);
}

bool ImportController::isFilterEnabled() const
{
    return m_filterProcessor.isEnabled();
}

void ImportController::setFilterCutoff(double cutoffFrequency)
{
    m_filterProcessor.setCutoffFrequency(cutoffFrequency);
}

double ImportController::filterCutoff() const
{
    return m_filterProcessor.cutoffFrequency();
}

bool ImportController::refreshImportedView()
{
    if (!m_importedData || !m_viewState || !m_plotter || !m_channelModel) {
        return false;
    }

    const qint64 latest = m_importedData->latestFrameIndex();
    if (latest < 0) {
        return false;
    }

    const int maxChannels = m_importedData->maxChannelCount();

    m_plotter->ensureChannelCount(maxChannels);
    m_channelModel->ensureChannelCount(maxChannels);
    m_viewState->setFrameSource(m_importedData);
    m_viewState->setViewEndIndex(latest);
    m_viewState->refreshHistoryWindow(true);
    return true;
}

bool ImportController::importCsvFile(const QString &filePath)
{
    if (!m_importedData || !m_viewState || !m_plotter || !m_channelModel) {
        const QString message = QStringLiteral("Import dependencies are not initialized.");
        if (m_importedSessionService) {
            m_importedSessionService->setImportError(message);
        }
        emit errorOccurred(message);
        return false;
    }

    QString errMsg;
    if (!m_importedData->importCsvFile(filePath, &errMsg)) {
        const QString message =
            errMsg.isEmpty() ? QStringLiteral("Failed to import CSV file.") : errMsg;
        if (m_importedSessionService) {
            m_importedSessionService->setImportError(message);
        }
        emit errorOccurred(message);
        return false;
    }

    const qint64 latest = m_importedData->latestFrameIndex();
    const int maxChannels = m_importedData->maxChannelCount();

    m_filterProcessor.reset();
    m_plotter->ensureChannelCount(maxChannels);
    m_channelModel->ensureChannelCount(maxChannels);
    m_viewState->setFrameSource(m_importedData);
    m_viewState->setViewEndIndex(latest);
    m_viewState->refreshHistoryWindow(true);

    if (m_importedSessionService) {
        m_importedSessionService->markImportSucceeded(
            m_importedData->importedFilePath(),
            m_importedData->frameCount(),
            maxChannels);
    }

    emit importSucceeded(filePath, m_importedData->frameCount(), maxChannels);
    return true;
}
