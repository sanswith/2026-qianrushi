#include "SerialController.h"

#include "SerialDataReceiver.h"
#include "TcpDataReceiver.h"
#include "TransportSessionService.h"

#include <QHostAddress>
#include <QNetworkAddressEntry>
#include <QNetworkInterface>
#include <QSerialPortInfo>
#include <QSet>
#include <QTimer>

namespace {
bool isCh340Device(const QSerialPortInfo &info)
{
    const QStringList tokens = {
        info.portName(),
        info.description(),
        info.manufacturer(),
        info.serialNumber(),
        info.systemLocation()
    };

    for (const QString &token : tokens) {
        const QString text = token.toLower();
        if (text.contains("ch340") || text.contains("ch341") || text.contains("wch") || text.contains("wch.cn")) {
            return true;
        }
    }
    return false;
}

bool isUsableIpv4Address(const QHostAddress &address)
{
    if (address.protocol() != QAbstractSocket::IPv4Protocol) {
        return false;
    }
    if (address.isNull() || address.isLoopback()) {
        return false;
    }
    const QString ip = address.toString().trimmed();
    if (ip.isEmpty() || ip == QLatin1String("0.0.0.0")) {
        return false;
    }
    return true;
}
}

SerialController::SerialController(QObject *parent)
    : QObject(parent)
{
}

void SerialController::setTransportSessionService(TransportSessionService *service)
{
    m_transportSessionService = service;
}

QList<QPair<QString, QString>> SerialController::availablePorts(const QString &preferredPort,
                                                                int *preferredIndex) const
{
    const auto infos = QSerialPortInfo::availablePorts();
    const int defaultIndex = findPreferredPortIndex(infos, preferredPort);
    QList<QPair<QString, QString>> ports;
    ports.reserve(infos.size());
    for (const QSerialPortInfo &info : infos) {
        ports.append({info.portName(), info.description()});
    }
    if (preferredIndex) {
        *preferredIndex = defaultIndex;
    }
    return ports;
}

QList<QPair<QString, QString>> SerialController::availableLocalIpAddresses(const QString &preferredIp,
                                                                           int *preferredIndex) const
{
    QList<QPair<QString, QString>> addresses;
    QSet<QString> seenIps;

    const auto interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &iface : interfaces) {
        const auto flags = iface.flags();
        if (!flags.testFlag(QNetworkInterface::IsUp)
            || !flags.testFlag(QNetworkInterface::IsRunning)
            || flags.testFlag(QNetworkInterface::IsLoopBack)) {
            continue;
        }

        const QString interfaceLabel = iface.humanReadableName().trimmed().isEmpty()
                                           ? iface.name()
                                           : iface.humanReadableName();
        for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
            const QHostAddress ipAddress = entry.ip();
            if (!isUsableIpv4Address(ipAddress)) {
                continue;
            }

            const QString ip = ipAddress.toString().trimmed();
            if (seenIps.contains(ip)) {
                continue;
            }
            seenIps.insert(ip);

            const QString netmask = entry.netmask().toString().trimmed();
            const QString display = netmask.isEmpty()
                                        ? QStringLiteral("%1 (%2)").arg(ip, interfaceLabel)
                                        : QStringLiteral("%1 (%2 / %3)").arg(ip, interfaceLabel, netmask);
            addresses.append({ip, display});
        }
    }

    if (preferredIndex) {
        *preferredIndex = findPreferredLocalIpIndex(addresses, preferredIp);
    }
    return addresses;
}

int SerialController::findPreferredPortIndex(const QList<QSerialPortInfo> &infos, const QString &preferredPort) const
{
    if (infos.isEmpty()) {
        return 0;
    }

    for (int i = 0; i < infos.size(); ++i) {
        if (isCh340Device(infos[i])) {
            return i;
        }
    }

    for (int i = 0; i < infos.size(); ++i) {
        if (infos[i].portName().compare(preferredPort, Qt::CaseInsensitive) == 0) {
            return i;
        }
    }

    return 0;
}

int SerialController::findPreferredLocalIpIndex(const QList<QPair<QString, QString>> &addresses,
                                                const QString &preferredIp) const
{
    if (addresses.isEmpty()) {
        return 0;
    }

    for (int i = 0; i < addresses.size(); ++i) {
        if (addresses[i].first == QLatin1String("192.168.0.112")) {
            return i;
        }
    }

    const QString trimmedPreferredIp = preferredIp.trimmed();
    if (!trimmedPreferredIp.isEmpty()) {
        for (int i = 0; i < addresses.size(); ++i) {
            if (addresses[i].first.compare(trimmedPreferredIp, Qt::CaseInsensitive) == 0) {
                return i;
            }
        }
    }

    return 0;
}

bool SerialController::start(const ConnectionConfig &config)
{
    stop();
    m_hasReceivedDataSinceStart = false;
    m_transportConnected = false;

    if (config.kind == ConnectionType::Serial && config.endpoint.trimmed().isEmpty()) {
        emit errorOccurred(QStringLiteral("串口名称为空，无法启动。"));
        return false;
    }
    if (config.kind == ConnectionType::Tcp && (config.host.trimmed().isEmpty() || config.port == 0)) {
        emit errorOccurred(QStringLiteral("网口本机 IP 或监听端口无效，无法启动。"));
        return false;
    }

    AbstractDataReceiver *receiver = nullptr;
    if (config.kind == ConnectionType::Tcp) {
        auto *tcpReceiver = new TcpDataReceiver(config.host, config.port, this);
        tcpReceiver->setTransportSessionService(m_transportSessionService);
        receiver = tcpReceiver;
    } else {
        receiver = new SerialDataReceiver(config.endpoint, config.serial, this);
    }
    connect(receiver, &AbstractDataReceiver::dataParsed, this, [this](const QList<double> &values) {
        m_hasReceivedDataSinceStart = true;
        emit dataParsed(values);
    });
    connect(receiver, &AbstractDataReceiver::connectionStateChanged, this, [this](bool connected) {
        if (m_transportConnected == connected) {
            return;
        }
        m_transportConnected = connected;
        emit transportConnectedChanged(connected);
    });
    connect(receiver, &AbstractDataReceiver::errorOccurred, this, &SerialController::errorOccurred);

    if (!receiver->start()) {
        receiver->deleteLater();
        return false;
    }

    m_receiver = receiver;
    m_running = true;
    m_connectionType = config.kind;
    m_currentEndpoint = (config.kind == ConnectionType::Tcp)
                            ? QStringLiteral("%1:%2").arg(config.host).arg(config.port)
                            : config.endpoint;
    if (config.kind == ConnectionType::Serial && !m_transportConnected) {
        m_transportConnected = true;
        emit transportConnectedChanged(true);
    }
    if (m_transportSessionService && config.kind == ConnectionType::Serial) {
        m_transportSessionService->setConfig(config);
        m_transportSessionService->markAcquisitionStarted();
    }
    emit runningChanged(true);

    if (config.kind == ConnectionType::Serial) {
        QTimer::singleShot(100, this, [this, receiver]() {
            if (!m_running || m_receiver != receiver || m_connectionType != ConnectionType::Serial) {
                return;
            }
            sendStartupCommand();
        });
    }

    return true;
}

void SerialController::stop()
{
    m_hasReceivedDataSinceStart = false;
    const bool wasRunning = m_running;
    const ConnectionType stoppedConnectionType = m_connectionType;

    if (m_receiver) {
        m_receiver->stop();
        m_receiver->deleteLater();
        m_receiver = nullptr;
    }
    m_currentEndpoint.clear();
    m_connectionType = ConnectionType::Serial;
    const bool wasConnected = m_transportConnected;
    m_transportConnected = false;

    if (m_running) {
        m_running = false;
        emit runningChanged(false);
    }
    if (wasConnected) {
        emit transportConnectedChanged(false);
    }
    if (m_transportSessionService && wasRunning && stoppedConnectionType == ConnectionType::Serial) {
        m_transportSessionService->markAcquisitionStopped();
    }
}


bool SerialController::isRunning() const
{
    return m_running;
}

bool SerialController::hasReceivedDataSinceStart() const
{
    return m_hasReceivedDataSinceStart;
}

bool SerialController::isTransportConnected() const
{
    return m_transportConnected;
}

bool SerialController::canSendCalibrationCommand() const
{
    if (!m_running || !m_receiver) {
        return false;
    }

    if (m_connectionType == ConnectionType::Tcp) {
        return m_transportConnected && m_hasReceivedDataSinceStart;
    }

    return true;
}

bool SerialController::sendCalibrationCommand()
{
    if (!m_running || !m_receiver) {
        emit errorOccurred(QStringLiteral("请先开始采集后再发送校准命令。"));
        return false;
    }

    if (m_connectionType == ConnectionType::Tcp && !m_hasReceivedDataSinceStart) {
        emit errorOccurred(QStringLiteral("TCP 正在监听中，请在接收到下位机数据后再发送校准命令。"));
        return false;
    }

    QByteArray cmd;
    cmd.append(char(0x00));
    if (m_connectionType == ConnectionType::Serial) {
        cmd.append("\r\n");
    }
    return m_receiver->sendBytes(cmd);
}

bool SerialController::sendStartupCommand()
{
    auto *receiver = serialReceiver();
    if (!m_running || !receiver || !receiver->isOpen()) {
        return false;
    }

    QByteArray cmd;
    cmd.append(char(0x1F));
    cmd.append("\r\n");
    return receiver->sendBytes(cmd);
}

bool SerialController::setDtr(bool enabled)
{
    auto *receiver = serialReceiver();
    if (!m_running || !receiver || !receiver->isOpen()) {
        emit errorOccurred(QStringLiteral("请先开始采集后再设置 DTR。"));
        return false;
    }
    return receiver->setDtr(enabled);
}

bool SerialController::setRts(bool enabled)
{
    auto *receiver = serialReceiver();
    if (!m_running || !receiver || !receiver->isOpen()) {
        emit errorOccurred(QStringLiteral("请先开始采集后再设置 RTS。"));
        return false;
    }
    return receiver->setRts(enabled);
}

bool SerialController::setBreakSignal(bool enabled)
{
    auto *receiver = serialReceiver();
    if (!m_running || !receiver || !receiver->isOpen()) {
        emit errorOccurred(QStringLiteral("请先开始采集后再设置 Break。"));
        return false;
    }
    return receiver->setBreakSignal(enabled);
}

SerialDataReceiver *SerialController::serialReceiver() const
{
    return qobject_cast<SerialDataReceiver *>(m_receiver);
}

QString SerialController::currentEndpointDescription() const
{
    return m_currentEndpoint;
}
