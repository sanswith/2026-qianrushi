#include "TcpDataReceiver.h"

#include "LiveTcpCaptureService.h"
#include "TransportSessionService.h"
#include "TransportTypes.h"

TcpDataReceiver::TcpDataReceiver(const QString &host, quint16 port, QObject *parent)
    : AbstractDataReceiver(parent)
    , m_capture(new LiveTcpCaptureService(this))
    , m_host(host)
    , m_port(port)
{
    if (m_capture) {
        connect(m_capture, &LiveTcpCaptureService::dataParsed,
                this, &AbstractDataReceiver::dataParsed);
        connect(m_capture, &LiveTcpCaptureService::connectionStateChanged,
                this, &AbstractDataReceiver::connectionStateChanged);
        connect(m_capture, &LiveTcpCaptureService::errorOccurred,
                this, &AbstractDataReceiver::errorOccurred);
    }
}

TcpDataReceiver::~TcpDataReceiver() = default;

void TcpDataReceiver::setTransportSessionService(TransportSessionService *service)
{
    if (!m_capture) {
        return;
    }

    m_capture->setTransportSessionService(service);
    m_capture->setTransportSessionFrameUpdatesEnabled(false);
}

bool TcpDataReceiver::start()
{
    if (!m_capture) {
        emit errorOccurred(QStringLiteral("TCP capture service is not available."));
        return false;
    }

    TransportConfig config;
    config.kind = TransportKind::Tcp;
    config.host = m_host;
    config.port = m_port;
    return m_capture->start(config);
}

void TcpDataReceiver::stop()
{
    if (m_capture) {
        m_capture->stop();
    }
}

bool TcpDataReceiver::sendBytes(const QByteArray &data)
{
    return m_capture ? m_capture->sendBytes(data) : false;
}

QString TcpDataReceiver::host() const
{
    return m_host;
}

quint16 TcpDataReceiver::port() const
{
    return m_port;
}
