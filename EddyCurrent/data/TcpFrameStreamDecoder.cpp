#include "TcpFrameStreamDecoder.h"

namespace {
const QByteArray kFrameHeader = QByteArray::fromHex("AABB");
const QByteArray kFrameTail = QByteArray::fromHex("BBAA");
}

TcpFrameStreamDecoder::DecodeResult TcpFrameStreamDecoder::appendBytes(const QByteArray &bytes)
{
    DecodeResult result;
    if (bytes.isEmpty()) {
        return result;
    }

    m_buffer.append(bytes);

    while (true) {
        const int headerIndex = m_buffer.indexOf(kFrameHeader);
        if (headerIndex < 0) {
            if (m_buffer.size() > kFrameHeader.size()) {
                m_buffer = m_buffer.right(kFrameHeader.size() - 1);
            }
            return result;
        }

        if (headerIndex > 0) {
            m_buffer.remove(0, headerIndex);
        }

        const int tailIndex = m_buffer.indexOf(kFrameTail, kFrameHeader.size());
        if (tailIndex < 0) {
            return result;
        }

        const QByteArray payload = m_buffer.mid(kFrameHeader.size(), tailIndex - kFrameHeader.size());
        m_buffer.remove(0, tailIndex + kFrameTail.size());

        if (payload.isEmpty() || (payload.size() % 2) != 0) {
            continue;
        }

        const QList<double> values = decodePayload(payload);
        if (!values.isEmpty()) {
            result.frames.append(values);
        }
    }
}

void TcpFrameStreamDecoder::reset()
{
    m_buffer.clear();
}

QList<double> TcpFrameStreamDecoder::decodePayload(const QByteArray &payload) const
{
    QList<double> values;
    values.reserve(payload.size() / 2);

    for (int i = 0; i + 1 < payload.size(); i += 2) {
        const uchar msb = static_cast<uchar>(payload.at(i));
        const uchar lsb = static_cast<uchar>(payload.at(i + 1));
        const qint16 value = static_cast<qint16>((msb << 8) | lsb);
        values.append(static_cast<double>(value));
    }

    return values;
}
