#include "roadview.h"

#include <QColor>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>

namespace TrafficMonitor {

RoadView::RoadView(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(230);
    setMaximumHeight(310);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void RoadView::setTargets(const QVector<RadarTarget> &targets)
{
    m_targets = targets;
    update();
}

void RoadView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(29, 37, 47));
    painter.setPen(QColor(231, 236, 242));
    painter.drawText(QRect(16, 8, width() - 32, 24),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("道路俯视示意 · %1 辆目标").arg(m_targets.size()));

    const QRectF road = QRectF(rect()).adjusted(72.0, 40.0, -28.0, -38.0);
    if (road.width() <= 0.0 || road.height() <= 0.0)
        return;

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(66, 75, 86));
    painter.drawRoundedRect(road, 8.0, 8.0);

    painter.setPen(QPen(QColor(241, 199, 91), 2.0));
    painter.drawLine(road.topLeft(), road.topRight());
    painter.drawLine(road.bottomLeft(), road.bottomRight());

    QPen lanePen(QColor(222, 227, 233, 180), 1.0, Qt::DashLine);
    painter.setPen(lanePen);
    for (int lane = 1; lane < 4; ++lane) {
        const qreal y = road.top() + road.height() * lane / 4.0;
        painter.drawLine(QPointF(road.left(), y), QPointF(road.right(), y));
    }

    painter.setPen(QColor(185, 196, 209));
    painter.drawText(QRectF(road.left(), road.bottom() + 6.0, road.width(), 20.0),
                     Qt::AlignCenter,
                     QStringLiteral("纵向距离原始码：0  →  8191"));
    painter.drawText(QRectF(road.left(), road.top() - 18.0, road.width(), 16.0),
                     Qt::AlignRight | Qt::AlignVCenter,
                     QStringLiteral("横向距离原始码：0  —  2047"));

    painter.save();
    painter.setClipRect(road);
    for (const RadarTarget &target : m_targets) {
        const qreal longitudinalRatio =
            static_cast<qreal>(target.longitudinalDistanceRaw) / 8191.0;
        const qreal lateralRatio =
            static_cast<qreal>(target.lateralDistanceRaw) / 2047.0;
        const QPointF center(
            road.left() + longitudinalRatio * road.width(),
            road.bottom() - lateralRatio * road.height());
        const QRectF vehicle(center.x() - 20.0, center.y() - 10.0, 40.0, 20.0);
        const QColor bodyColor = QColor::fromHsv((target.id * 53) % 360, 170, 235);

        painter.setPen(QPen(QColor(20, 25, 30), 1.0));
        painter.setBrush(bodyColor);
        painter.drawRoundedRect(vehicle, 5.0, 5.0);

        painter.setPen(QPen(QColor(235, 243, 250), 1.0));
        painter.setBrush(QColor(178, 211, 230));
        painter.drawRoundedRect(
            QRectF(vehicle.left() + 8.0, vehicle.top() + 3.0, 15.0, 14.0), 3.0, 3.0);
        painter.drawText(vehicle, Qt::AlignCenter, QString::number(target.id));
    }
    painter.restore();
}

} // namespace TrafficMonitor
