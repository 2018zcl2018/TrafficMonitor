#include "protocol/radarframe.h"

namespace TrafficMonitor {

bool decodeFrame(const QByteArray &frame, RadarTarget *target, QString *error)
{
    if (target == nullptr) {
        if (error != nullptr)
            *error = QStringLiteral("目标数据指针为空");
        return false;
    }

    if (frame.size() != RadarFrameSize) {
        if (error != nullptr)
            *error = QStringLiteral("帧长度错误：期望 14 字节");
        return false;
    }

    const auto byteAt = [&frame](int index) {
        return static_cast<quint8>(frame.at(index));
    };

    if (byteAt(0) != 0xAA || byteAt(1) != 0xAA) {
        if (error != nullptr)
            *error = QStringLiteral("帧头错误");
        return false;
    }
    if (byteAt(12) != 0x55 || byteAt(13) != 0x55) {
        if (error != nullptr)
            *error = QStringLiteral("帧尾错误");
        return false;
    }

    const quint8 b0 = byteAt(4);
    const quint8 b1 = byteAt(5);
    const quint8 b2 = byteAt(6);
    const quint8 b3 = byteAt(7);
    const quint8 b4 = byteAt(8);
    const quint8 b5 = byteAt(9);
    const quint8 b6 = byteAt(10);
    const quint8 b7 = byteAt(11);

    target->id = b0;
    target->lengthMeters = byteAt(2);
    target->widthMeters = byteAt(3);
    target->longitudinalDistanceRaw =
        static_cast<quint16>((static_cast<quint16>(b1) << 5) | (b2 >> 3));
    target->lateralDistanceRaw =
        static_cast<quint16>((static_cast<quint16>(b2 & 0x07) << 8) | b3);
    target->longitudinalVelocityRaw =
        static_cast<quint16>((static_cast<quint16>(b4) << 2) | (b5 >> 6));
    target->lateralVelocityRaw =
        static_cast<quint16>((static_cast<quint16>(b5 & 0x3F) << 3) | (b6 >> 5));
    target->reserved = static_cast<quint8>((b6 >> 3) & 0x03);
    target->dynamicPropertyRaw = static_cast<quint8>(b6 & 0x07);
    target->rcsRaw = b7;
    target->frame = frame;
    return true;
}

} // namespace TrafficMonitor
