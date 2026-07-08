// SerialDataReceiver.cpp
#include "SerialDataReceiver.h"

namespace {
QSerialPort::DataBits toQtDataBits(SerialDataBits value)
{
    switch (value) {
    case SerialDataBits::Data5:
        return QSerialPort::Data5;
    case SerialDataBits::Data6:
        return QSerialPort::Data6;
    case SerialDataBits::Data7:
        return QSerialPort::Data7;
    case SerialDataBits::Data8:
    default:
        return QSerialPort::Data8;
    }
}

QSerialPort::StopBits toQtStopBits(SerialStopBits value)
{
    switch (value) {
    case SerialStopBits::OneAndHalf:
        return QSerialPort::OneAndHalfStop;
    case SerialStopBits::Two:
        return QSerialPort::TwoStop;
    case SerialStopBits::One:
    default:
        return QSerialPort::OneStop;
    }
}

QSerialPort::Parity toQtParity(SerialParity value)
{
    switch (value) {
    case SerialParity::Odd:
        return QSerialPort::OddParity;
    case SerialParity::Even:
        return QSerialPort::EvenParity;
    case SerialParity::None:
    default:
        return QSerialPort::NoParity;
    }
}

QSerialPort::FlowControl toQtFlowControl(SerialFlowControl value)
{
    switch (value) {
    case SerialFlowControl::Hardware:
        return QSerialPort::HardwareControl;
    case SerialFlowControl::Software:
        return QSerialPort::SoftwareControl;
    case SerialFlowControl::None:
    default:
        return QSerialPort::NoFlowControl;
    }
}
}

SerialDataReceiver::SerialDataReceiver(const QString &portName, const SerialConfig &config, QObject *parent)
    : AbstractDataReceiver(parent), m_portName(portName), m_config(config) {
    m_serial = new QSerialPort(this);
}

bool SerialDataReceiver::start() {
    m_serial->setPortName(m_portName);
    m_serial->setBaudRate(m_config.baudRate);
    m_serial->setDataBits(toQtDataBits(m_config.dataBits));
    m_serial->setStopBits(toQtStopBits(m_config.stopBits));
    m_serial->setParity(toQtParity(m_config.parity));
    m_serial->setFlowControl(toQtFlowControl(m_config.flowControl));
    if (m_serial->open(QIODevice::ReadWrite)) {
        m_serial->clear();
        connect(m_serial, &QSerialPort::readyRead, this, &SerialDataReceiver::onReadyRead);
        emit connectionStateChanged(true);
        return true;
    }
    emit errorOccurred(m_serial->errorString());
    return false;
}

void SerialDataReceiver::stop() {
    const bool wasOpen = m_serial && m_serial->isOpen();
    m_serial->close();
    if (wasOpen) {
        emit connectionStateChanged(false);
    }
}

bool SerialDataReceiver::sendBytes(const QByteArray &data)
{
    if (!m_serial || !m_serial->isOpen()) {
        emit errorOccurred("串口未打开，无法发送校准命令。");
        return false;
    }

    qint64 written = m_serial->write(data);
    if (written != data.size()) {
        emit errorOccurred(QString("发送失败：%1").arg(m_serial->errorString()));
        return false;
    }

    if (!m_serial->waitForBytesWritten(100)) {
        emit errorOccurred(QString("发送超时：%1").arg(m_serial->errorString()));
        return false;
    }

    return true;
}

bool SerialDataReceiver::setDtr(bool enabled)
{
    if (!m_serial || !m_serial->isOpen()) {
        emit errorOccurred("串口未打开，无法设置 DTR。");
        return false;
    }
    if (!m_serial->setDataTerminalReady(enabled)) {
        emit errorOccurred(QString("设置 DTR 失败：%1").arg(m_serial->errorString()));
        return false;
    }
    return true;
}

bool SerialDataReceiver::setRts(bool enabled)
{
    if (!m_serial || !m_serial->isOpen()) {
        emit errorOccurred("串口未打开，无法设置 RTS。");
        return false;
    }
    if (!m_serial->setRequestToSend(enabled)) {
        emit errorOccurred(QString("设置 RTS 失败：%1").arg(m_serial->errorString()));
        return false;
    }
    return true;
}

bool SerialDataReceiver::setBreakSignal(bool enabled)
{
    if (!m_serial || !m_serial->isOpen()) {
        emit errorOccurred("串口未打开，无法设置 Break。");
        return false;
    }
    if (!m_serial->setBreakEnabled(enabled)) {
        emit errorOccurred(QString("设置 Break 失败：%1").arg(m_serial->errorString()));
        return false;
    }
    return true;
}

bool SerialDataReceiver::isOpen() const
{
    return m_serial && m_serial->isOpen();
}

QString SerialDataReceiver::portName() const
{
    return m_portName;
}

void SerialDataReceiver::onReadyRead() {
    m_buffer.append(m_serial->readAll());
    // 自动丢弃帧头 $ 之前的脏数据
    int firstDollar = m_buffer.indexOf('$');
    if (firstDollar > 0) m_buffer.remove(0, firstDollar);

    while (m_buffer.contains('$') && m_buffer.contains(';')) {
        int start = m_buffer.indexOf('$');
        int end = m_buffer.indexOf(';');
        if (start < end) {
            QString content = QString::fromLatin1(m_buffer.mid(start + 1, end - start - 1));
            // 协议解析逻辑
            QString clean = content.remove(QRegularExpression("[^0-9.\\-\\s]"));
            QStringList list = clean.trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            
            QList<double> values;
            for (const QString &s : list) {
                bool ok;
                double v = s.toDouble(&ok);
                if (ok) values.append(v);
            }
            if (!values.isEmpty()) emit dataParsed(values);
            m_buffer.remove(0, end + 1);
        } else {
            m_buffer.remove(0, end + 1);
        }
    }
}
