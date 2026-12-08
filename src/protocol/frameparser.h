#pragma once

#include "protocol/radarframe.h"

#include <QByteArray>
#include <QVector>

namespace TrafficMonitor {

class FrameParser
{
public:
    QVector<RadarTarget> feed(const QByteArray &bytes);
    QVector<RadarTarget> feedDatagram(const QByteArray &datagram);
    quint64 invalidFrameCount() const { return m_invalidFrameCount; }
    void reset();

private:
    QByteArray m_buffer;
    quint64 m_invalidFrameCount = 0;
};

} // namespace TrafficMonitor
