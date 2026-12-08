#include "protocol/frameparser.h"

#include <QCoreApplication>
#include <QDebug>

using namespace TrafficMonitor;

static void require(bool condition, const char *message)
{
    if (!condition)
        qFatal("%s", message);
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const QByteArray sample = QByteArray::fromHex("AAAA0B06004E2404802000805555");

    RadarTarget target;
    QString error;
    require(decodeFrame(sample, &target, &error), "protocol example should decode");
    require(target.id == 0, "object ID");
    require(target.lengthMeters == 11 && target.widthMeters == 6, "dimensions");
    require(target.longitudinalDistanceRaw == 2500, "longitudinal distance bits");
    require(target.lateralDistanceRaw == 1028, "lateral distance bits");
    require(target.longitudinalVelocityRaw == 512, "longitudinal velocity bits");
    require(target.lateralVelocityRaw == 256, "lateral velocity bits");
    require(target.reserved == 0 && target.dynamicPropertyRaw == 0, "reserved and dynamic bits");
    require(target.rcsRaw == 0x80, "RCS");

    FrameParser parser;
    QVector<RadarTarget> parsed = parser.feed(QByteArray::fromHex("1234AAAA0B06"));
    require(parsed.isEmpty(), "incomplete frame should be buffered");
    parsed = parser.feed(QByteArray::fromHex("004E2404802000805555"));
    require(parsed.size() == 1 && parsed.first().id == 0, "fragmented frame should be reassembled");

    const QByteArray corrupt = QByteArray::fromHex("AAAA0B06004E2404802000805554");
    parsed = parser.feed(corrupt + sample + sample);
    require(parsed.size() == 2, "parser should recover after bad tail and parse concatenated frames");
    require(parser.invalidFrameCount() == 1, "bad frame should be counted once");

    FrameParser datagramParser;
    parsed = datagramParser.feedDatagram(sample.left(6));
    require(parsed.isEmpty(), "incomplete UDP datagram should be discarded");
    parsed = datagramParser.feedDatagram(sample.mid(6));
    require(parsed.isEmpty(), "separate UDP datagrams must not be joined");
    require(datagramParser.invalidFrameCount() == 1, "incomplete datagram should be counted");
    parsed = datagramParser.feedDatagram(sample + sample);
    require(parsed.size() == 2, "a datagram may contain multiple complete frames");

    qInfo() << "Protocol tests passed";
    return 0;
}
