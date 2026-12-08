#pragma once

#include <QByteArray>
#include <QString>
#include <QtGlobal>

namespace TrafficMonitor {

static const int RadarFrameSize = 14;

struct RadarTarget
{
    quint8 id = 0;
    quint8 lengthMeters = 0;
    quint8 widthMeters = 0;
    quint16 longitudinalDistanceRaw = 0;
    quint16 lateralDistanceRaw = 0;
    quint16 longitudinalVelocityRaw = 0;
    quint16 lateralVelocityRaw = 0;
    quint8 reserved = 0;
    quint8 dynamicPropertyRaw = 0;
    quint8 rcsRaw = 0;
    QByteArray frame;
};

bool decodeFrame(const QByteArray &frame, RadarTarget *target, QString *error = nullptr);

} // namespace TrafficMonitor
