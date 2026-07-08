#ifndef TCPDATARECEIVER_H
#define TCPDATARECEIVER_H

#include "AbstractDataReceiver.h"

class LiveTcpCaptureService;
class TransportSessionService;

class TcpDataReceiver : public AbstractDataReceiver
{
    Q_OBJECT
public:
    explicit TcpDataReceiver(const QString &host, quint16 port, QObject *parent = nullptr);
    ~TcpDataReceiver() override;

    void setTransportSessionService(TransportSessionService *service);

    bool start() override;
    void stop() override;
    bool sendBytes(const QByteArray &data) override;

    QString host() const;
    quint16 port() const;

private:
    LiveTcpCaptureService *m_capture = nullptr;
    QString m_host;
    quint16 m_port = 0;
};

#endif // TCPDATARECEIVER_H
