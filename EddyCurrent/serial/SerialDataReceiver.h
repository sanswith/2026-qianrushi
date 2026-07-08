// SerialDataReceiver.h
#ifndef SERIALDATARECEIVER_H
#define SERIALDATARECEIVER_H

#include "AbstractDataReceiver.h"
#include "SerialConfig.h"
#include <QSerialPort>
#include <QRegularExpression>

class SerialDataReceiver : public AbstractDataReceiver {
    Q_OBJECT
public:
    explicit SerialDataReceiver(const QString &portName, const SerialConfig &config, QObject *parent = nullptr);
    bool start() override;
    void stop() override;
    bool sendBytes(const QByteArray &data) override;
    bool setDtr(bool enabled);
    bool setRts(bool enabled);
    bool setBreakSignal(bool enabled);
    bool isOpen() const;
    QString portName() const;


private slots:
    void onReadyRead();

private:
    QSerialPort *m_serial;
    QByteArray m_buffer;
    QString m_portName;
    SerialConfig m_config;
};

#endif
