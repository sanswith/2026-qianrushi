// AcquisitionController.cpp
#include "AcquisitionController.h"

#include "ChannelModel.h"
#include "CScanWidget.h"
#include "FrameRecord.h"
#include "RealTimePlotter.h"
#include "SerialController.h"
#include "SessionDataStore.h"
#include "ViewStateController.h"

AcquisitionController::AcquisitionController(QObject *parent)
    : QObject(parent)
{
}

void AcquisitionController::setDependencies(SerialController    *serial,
                                             SessionDataStore    *store,
                                             ViewStateController *viewState,
                                             RealTimePlotter     *plotter,
                                             CScanWidget         *cscan,
                                             ChannelModel        *channelModel)
{
    m_serial       = serial;
    m_store        = store;
    m_viewState    = viewState;
    m_plotter      = plotter;
    m_cscan        = cscan;
    m_channelModel = channelModel;
}

bool AcquisitionController::isRunning() const
{
    return m_serial && m_serial->isRunning();
}

void AcquisitionController::setFilterEnabled(bool enabled)
{
    m_filterProcessor.setEnabled(enabled);
}

bool AcquisitionController::isFilterEnabled() const
{
    return m_filterProcessor.isEnabled();
}

void AcquisitionController::setFilterCutoff(double cutoffFrequency)
{
    m_filterProcessor.setCutoffFrequency(cutoffFrequency);
}

double AcquisitionController::filterCutoff() const
{
    return m_filterProcessor.cutoffFrequency();
}

void AcquisitionController::resetFilter()
{
    m_filterProcessor.reset();
}

void AcquisitionController::toggleAcquisition(const ConnectionConfig &config)
{
    if (!isRunning()) {
        startAcquisition(config);
    } else {
        stopAcquisition();
    }
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

void AcquisitionController::startAcquisition(const ConnectionConfig &config)
{
    if (!m_serial || !m_store || !m_viewState || !m_plotter) {
        emit errorOccurred(QStringLiteral("内部模块未初始化，无法开始采集。"));
        return;
    }

    if (config.effectiveEndpoint().trimmed().isEmpty()) {
        emit errorOccurred(config.kind == ConnectionType::Tcp
                               ? QStringLiteral("本机 IP 地址为空，无法开始采集。")
                               : QStringLiteral("未选择串口，无法开始采集。"));
        return;
    }

    // Ensure the session CSV file is ready
    m_viewState->setFrameSource(m_store);
    if (!m_store->ensureSessionFile()) {
        emit errorOccurred(QStringLiteral("采集CSV文件不可写，将仅在内存显示。"));
    }

    // Attempt to restore any existing session history
    const bool restored = restoreCaptureSessionView();
    if (!restored) {
        prepareEmptyCaptureView();
    }
    resetFilter();
    emit sessionRestored(restored);

    // Open the serial port
    if (!m_serial->start(config)) {
        emit errorOccurred(
            config.kind == ConnectionType::Tcp
                ? QString(QStringLiteral("无法启动网口监听：%1:%2\n请检查本机 IP、监听端口，或确认下位机是否会主动作为客户端连接。"))
                      .arg(config.host)
                      .arg(config.port)
                : QString(QStringLiteral("无法打开串口：%1\n请检查设备是否连接或被其他程序占用。"))
                      .arg(config.endpoint));
        return;
    }

    // Enter live mode
    m_viewState->setViewEndIndex(-1);
    m_plotter->setFollowLatest(true);
    emit acquisitionStarted();
}

void AcquisitionController::stopAcquisition()
{
    if (!m_serial) return;
    m_serial->stop();

    if (m_plotter) m_plotter->setFollowLatest(false);
    if (m_viewState && m_store) {
        m_viewState->setViewEndIndex(m_store->latestFrameIndex());
        m_viewState->refreshHistoryWindow(true);
    }

    emit acquisitionStopped();
}

void AcquisitionController::prepareEmptyCaptureView()
{
    if (m_plotter) {
        m_plotter->reset();
        m_plotter->setFollowLatest(true);
        m_plotter->ensureChannelCount(0);
    }
    if (m_cscan)        m_cscan->initializeWithValue(0.0);
    if (m_channelModel) m_channelModel->reset();
    if (m_viewState)    m_viewState->setViewEndIndex(-1);
}

bool AcquisitionController::restoreCaptureSessionView()
{
    if (!m_store || !m_plotter || !m_viewState) return false;

    m_viewState->setFrameSource(m_store);
    const qint64 latestIndex = m_store->latestFrameIndex();
    if (latestIndex < 0) return false;

    const int     windowSize     = qMax(1, m_plotter->maxPoints());
    const qint64  viewStartIndex = qMax<qint64>(0, latestIndex - windowSize + 1);
    const QList<FrameRecord> frames = m_store->readRange(viewStartIndex, latestIndex);
    if (frames.isEmpty()) return false;

    int maxChannels = 0;
    for (const FrameRecord &frame : frames) {
        maxChannels = qMax(maxChannels, frame.values.size());
    }

    m_plotter->reset();

    if (m_cscan) {
        if (frames.isEmpty()) {
            if (maxChannels > 0) m_cscan->initializeWithValue(0.0, maxChannels);
            else m_cscan->initializeWithValue(0.0);
        } else {
            m_cscan->setRealtimeWindow(frames, viewStartIndex, latestIndex);
        }
    }

    if (m_channelModel) {
        m_channelModel->reset();
        if (maxChannels > 0) m_channelModel->ensureChannelCount(maxChannels);
    }

    if (maxChannels > 0) m_plotter->ensureChannelCount(maxChannels);

    m_viewState->setViewEndIndex(latestIndex);
    m_viewState->refreshHistoryWindow(true);
    return true;
}

// qint64 AcquisitionController::onFrameReceived(const QList<double> &values)
// {
//     if (values.isEmpty() || !m_store || !m_plotter) return -1;

//     const qint64 frameIndex = m_store->appendFrame(values);
//     const QList<double> displayValues = m_filterProcessor.processFrame(values);

//     m_plotter->ensureChannelCount(displayValues.size());
//     if (m_channelModel) m_channelModel->ensureChannelCount(displayValues.size());
//     m_plotter->addData(displayValues, frameIndex);
//     if (m_cscan) m_cscan->addFrame(frameIndex, displayValues);
//     if (m_viewState) m_viewState->setViewEndIndex(frameIndex);

//     emit frameIndexUpdated(frameIndex, displayValues.size());
//     return frameIndex;
// }


//=======================================================================
qint64 AcquisitionController::onFrameReceived(const QList<double> &values)
{
    if (values.isEmpty() || !m_store || !m_plotter) return -1; //


    const qint64 frameIndex = m_store->appendFrame(values); //


    m_plotter->ensureChannelCount(values.size()); //
    if (m_channelModel) m_channelModel->ensureChannelCount(values.size()); //

    // 🌟 【图一驱动】：根据你的更正，图一任何时候都【始终绘制未滤波的原始毛刺信号】
    m_plotter->addData(values, frameIndex);


    bool filterActive = isFilterEnabled(); // 集中获取当前界面上的滤波开关状态
    QList<double> processedValues;         // 专门用来供给 图二 和 图三（C扫）的联动数据包

    if (filterActive) {

        processedValues = m_filterProcessor.processFrame(values); //
    } else {

        processedValues = values;
    }


    if (m_cscan) m_cscan->addFrame(frameIndex, processedValues); //
    if (m_viewState) m_viewState->setViewEndIndex(frameIndex); //

    emit dualDataReady(frameIndex, values, processedValues, filterActive);

    emit frameIndexUpdated(frameIndex, processedValues.size()); //
    return frameIndex;
}
//============================================================================
