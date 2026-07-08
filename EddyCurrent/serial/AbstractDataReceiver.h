// AbstractDataReceiver.h
#ifndef ABSTRACTDATARECEIVER_H
#define ABSTRACTDATARECEIVER_H

#include <QObject>
#include <QList>
#include <QByteArray>

class AbstractDataReceiver : public QObject {
    Q_OBJECT
public:
    explicit AbstractDataReceiver(QObject *parent = nullptr) : QObject(parent) {}
    virtual bool start() = 0; // 开启接收
    virtual void stop() = 0;  // 停止接收
    virtual bool sendBytes(const QByteArray &data) = 0; // 发送原始字节

signals:
    // 当解析出一包有效数据（多个传感器值）时发射此信号
    void dataParsed(const QList<double> &values);
    void connectionStateChanged(bool connected);
    // 错误信息信号
    void errorOccurred(const QString &msg);
};

#endif