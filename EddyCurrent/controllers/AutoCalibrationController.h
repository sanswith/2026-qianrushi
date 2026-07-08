#ifndef AUTOCALIBRATIONCONTROLLER_H
#define AUTOCALIBRATIONCONTROLLER_H

#include <QList>
#include <QObject>
#include <QElapsedTimer>
#include <QVector>

class SerialController;

class AutoCalibrationController : public QObject
{
    Q_OBJECT
public:
    explicit AutoCalibrationController(QObject *parent = nullptr);

    void setSerialController(SerialController *serialController);

    void setEnabled(bool enabled);
    void setThreshold(double threshold);
    void setDurationMs(int durationMs);
    void setRunning(bool running);
    void triggerInitialCalibrationAfterStart();

    bool isEnabled() const;
    double threshold() const;
    int durationMs() const;
    bool isActive() const;

    void evaluate(const QList<double> &values);
    void resetRuntimeState();

signals:
    void calibrationTriggered(const QString &message);
    void initialCalibrationTriggered(const QString &message);

private:
    void trySendInitialCalibration();

    SerialController *m_serialController = nullptr;
    bool m_enabled = false;
    double m_threshold = 20.0;
    int m_durationMs = 1000;
    QVector<qint64> m_channelOverThresholdStartMs;
    qint64 m_interChannelOverThresholdStartMs = -1;
    bool m_triggered = false;
    bool m_initialCalibrationSent = false;
    bool m_initialCalibrationPending = false;
    QElapsedTimer m_timer;
};

#endif // AUTOCALIBRATIONCONTROLLER_H