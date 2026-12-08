#include "protocol/frameparser.h"

namespace TrafficMonitor {

QVector<RadarTarget> FrameParser::feed(const QByteArray &bytes)
{
    m_buffer.append(bytes);
    QVector<RadarTarget> targets;
    const QByteArray header = QByteArray::fromHex("AAAA");

    while (!m_buffer.isEmpty()) {
        const int headerIndex = m_buffer.indexOf(header);
        if (headerIndex < 0) {
            const bool keepLastHeaderByte = m_buffer.endsWith(char(0xAA));
            m_buffer = keepLastHeaderByte ? QByteArray(1, char(0xAA)) : QByteArray();
            break;
        }

        if (headerIndex > 0)
            m_buffer.remove(0, headerIndex);
        if (m_buffer.size() < RadarFrameSize)
            break;

        RadarTarget target;
        const QByteArray candidate = m_buffer.left(RadarFrameSize);
        if (decodeFrame(candidate, &target)) {
            targets.append(target);
            m_buffer.remove(0, RadarFrameSize);
        } else {
            ++m_invalidFrameCount;
            m_buffer.remove(0, 1);
        }
    }

    return targets;
}

QVector<RadarTarget> FrameParser::feedDatagram(const QByteArray &datagram)
{
    m_buffer.clear();
    QVector<RadarTarget> targets = feed(datagram);
    if (!m_buffer.isEmpty()) {
        ++m_invalidFrameCount;
        m_buffer.clear();
    }
    return targets;
}

void FrameParser::reset()
{
    m_buffer.clear();
    m_invalidFrameCount = 0;
}

} // namespace TrafficMonitor
