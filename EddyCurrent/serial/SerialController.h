#ifndef SERIALCONTROLLER_H
#define SERIALCONTROLLER_H

#include <QObject>
#include <QList>
#include <QPair>

#include "AbstractDataReceiver.h"
#include "ConnectionConfig.h"

class QSerialPortInfo;

class SerialDataReceiver;
class TransportSessionService;

class SerialController : public QObject
{
    Q_OBJECT
public:
    explicit SerialController(QObject *parent = nullptr);

    QList<QPair<QString, QString>> availablePorts(const QString &preferredPort = QString(),
                                                  int *preferredIndex = nullptr) const;
    QList<QPair<QString, QString>> availableLocalIpAddresses(const QString &preferredIp = QString(),
                                                             int *preferredIndex = nullptr) const;

    bool start(const ConnectionConfig &config);
    void stop();
    bool isRunning() const;
    bool hasReceivedDataSinceStart() const;
    bool isTransportConnected() const;
    bool canSendCalibrationCommand() const;
    void setTransportSessionService(TransportSessionService *service);

    bool sendCalibrationCommand();
    bool sendStartupCommand();
    bool setDtr(bool enabled);
    bool setRts(bool enabled);
    bool setBreakSignal(bool enabled);

signals:
    void dataParsed(const QList<double> &values);
    void errorOccurred(const QString &msg);
    void runningChanged(bool running);
    void transportConnectedChanged(bool connected);

private:
    int findPreferredPortIndex(const QList<QSerialPortInfo> &infos, const QString &preferredPort) const;
    int findPreferredLocalIpIndex(const QList<QPair<QString, QString>> &addresses,
                                  const QString &preferredIp) const;
    SerialDataReceiver *serialReceiver() const;
    QString currentEndpointDescription() const;

    AbstractDataReceiver *m_receiver = nullptr;
    bool m_running = false;
    bool m_hasReceivedDataSinceStart = false;
    bool m_transportConnected = false;
    ConnectionType m_connectionType = ConnectionType::Serial;
    QString m_currentEndpoint;
    TransportSessionService *m_transportSessionService = nullptr;
};

#endif // SERIALCONTROLLER_H
