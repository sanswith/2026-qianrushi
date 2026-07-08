#include "AutoCalibrationController.h"

#include "SerialController.h"

#include <QTimer>
#include <QtMath>

AutoCalibrationController::AutoCalibrationController(QObject *parent)
    : QObject(parent)
{
}

void AutoCalibrationController::setSerialController(SerialController *serialController)
{
    m_serialController = serialController;
}

void AutoCalibrationController::setEnabled(bool enabled)
{
    m_enabled = enabled;
    resetRuntimeState();
}

void AutoCalibrationController::setThreshold(double threshold)
{
    m_threshold = threshold;
    resetRuntimeState();
}

void AutoCalibrationController::setDurationMs(int durationMs)
{
    m_durationMs = durationMs;
    resetRuntimeState();
}

void AutoCalibrationController::setRunning(bool running)
{
    if (running) {
        m_timer.start();
        m_initialCalibrationSent = false;
        m_initialCalibrationPending = false;
    } else {
        m_initialCalibrationSent = false;
        m_initialCalibrationPending = false;
    }
    resetRuntimeState();
}

void AutoCalibrationController::triggerInitialCalibrationAfterStart()
{
    if (m_initialCalibrationSent) {
        return;
    }

    m_initialCalibrationPending = true;

    QTimer::singleShot(150, this, [this]() {
        if (m_initialCalibrationSent || !m_serialController || !m_serialController->isRunning()) {
            return;
        }

        trySendInitialCalibration();
    });
}

bool AutoCalibrationController::isEnabled() const
{
    return m_enabled;
}

double AutoCalibrationController::threshold() const
{
    return m_threshold;
}

int AutoCalibrationController::durationMs() const
{
    return m_durationMs;
}

bool AutoCalibrationController::isActive() const
{
    return m_enabled
        && m_serialController
        && m_serialController->isRunning()
        && m_durationMs > 0
        && m_threshold >= 0.0;
}

void AutoCalibrationController::evaluate(const QList<double> &values)
{
    trySendInitialCalibration();

    if (!isActive() || values.isEmpty() || !m_serialController) {
        return;
    }

    if (!m_timer.isValid()) {
        m_timer.start();
    }

    if (m_channelOverThresholdStartMs.size() != values.size()) {
        m_channelOverThresholdStartMs = QVector<qint64>(values.size(), -1);
        m_triggered = false;
    }

    const qint64 nowMs = m_timer.elapsed();
    bool anyAboveThreshold = false;
    int triggeredChannel = -1;

    for (int i = 0; i < values.size(); ++i) {
        const bool aboveThreshold = qAbs(values[i]) > m_threshold;
        anyAboveThreshold = anyAboveThreshold || aboveThreshold;

        if (aboveThreshold) {
            if (m_channelOverThresholdStartMs[i] < 0) {
                m_channelOverThresholdStartMs[i] = nowMs;
            } else if (!m_triggered
                       && nowMs - m_channelOverThresholdStartMs[i] >= m_durationMs) {
                triggeredChannel = i;
                break;
            }
        } else {
            m_channelOverThresholdStartMs[i] = -1;
        }
    }

    double minValue = values.first();
    double maxValue = values.first();
    for (int i = 1; i < values.size(); ++i) {
        minValue = qMin(minValue, values[i]);
        maxValue = qMax(maxValue, values[i]);
    }

    const double interChannelDifference = maxValue - minValue;
    const bool hasInterChannelDifference = interChannelDifference > m_threshold;

    if (triggeredChannel >= 0) {
        if (m_serialController->sendCalibrationCommand()) {
            m_triggered = true;
            emit calibrationTriggered(
                QStringLiteral("自动校准已触发：通道 %1 持续超阈值 %2 ms")
                    .arg(triggeredChannel + 1)
                    .arg(m_durationMs));
        }
        return;
    }

    if (hasInterChannelDifference) {
        if (m_interChannelOverThresholdStartMs < 0) {
            m_interChannelOverThresholdStartMs = nowMs;
        } else if (!m_triggered
                   && nowMs - m_interChannelOverThresholdStartMs >= m_durationMs) {
            if (m_serialController->sendCalibrationCommand()) {
                m_triggered = true;
                emit calibrationTriggered(
                    QStringLiteral("自动校准已触发：通道间差值持续超阈值 %1 ms（差值 %2）")
                        .arg(m_durationMs)
                        .arg(interChannelDifference, 0, 'f', 1));
            }
            return;
        }
    } else {
        m_interChannelOverThresholdStartMs = -1;
    }

    if (!anyAboveThreshold && !hasInterChannelDifference) {
        m_triggered = false;
    }
}

void AutoCalibrationController::resetRuntimeState()
{
    m_channelOverThresholdStartMs.clear();
    m_interChannelOverThresholdStartMs = -1;
    m_triggered = false;
}

void AutoCalibrationController::trySendInitialCalibration()
{
    if (!m_initialCalibrationPending || m_initialCalibrationSent || !m_serialController) {
        return;
    }

    if (!m_serialController->isRunning() || !m_serialController->canSendCalibrationCommand()) {
        return;
    }

    if (m_serialController->sendCalibrationCommand()) {
        m_initialCalibrationSent = true;
        m_initialCalibrationPending = false;
        emit initialCalibrationTriggered(
            QStringLiteral("首次采集连接成功后，系统已自动发送一次校准命令。"));
    }
}