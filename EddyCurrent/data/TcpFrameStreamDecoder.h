#ifndef TCPFRAMESTREAMDECODER_H
#define TCPFRAMESTREAMDECODER_H

#include <QByteArray>
#include <QList>

class TcpFrameStreamDecoder
{
public:
    struct DecodeResult {
        QList<QList<double>> frames;
    };

    DecodeResult appendBytes(const QByteArray &bytes);
    void reset();

private:
    QList<double> decodePayload(const QByteArray &payload) const;

    QByteArray m_buffer;
};

#endif // TCPFRAMESTREAMDECODER_H
