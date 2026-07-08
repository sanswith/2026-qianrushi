#ifndef TRANSPORTTYPES_H
#define TRANSPORTTYPES_H

#include <QString>
#include <QtGlobal>

enum class TransportKind {
    Serial,
    Tcp
};

enum class SerialDataBits {
    Data5 = 5,
    Data6 = 6,
    Data7 = 7,
    Data8 = 8
};

enum class SerialStopBits {
    One = 1,
    OneAndHalf = 3,
    Two = 2
};

enum class SerialParity {
    None = 0,
    Even = 2,
    Odd = 3
};

enum class SerialFlowControl {
    None,
    Hardware,
    Software
};

struct SerialTransportConfig {
    qint32 baudRate = 115200;
    SerialDataBits dataBits = SerialDataBits::Data8;
    SerialStopBits stopBits = SerialStopBits::One;
    SerialParity parity = SerialParity::None;
    SerialFlowControl flowControl = SerialFlowControl::None;
};

struct TransportConfig {
    TransportKind kind = TransportKind::Serial;
    QString endpoint;
    SerialTransportConfig serial;
    QString host = QStringLiteral("192.168.0.112");
    quint16 port = 6000;

    bool isTcp() const
    {
        return kind == TransportKind::Tcp;
    }

    bool isSerial() const
    {
        return kind == TransportKind::Serial;
    }

    QString effectiveEndpoint() const
    {
        return isTcp() ? host.trimmed() : endpoint.trimmed();
    }
};

#endif // TRANSPORTTYPES_H
