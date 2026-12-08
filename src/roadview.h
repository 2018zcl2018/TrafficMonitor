#pragma once

#include "protocol/radarframe.h"

#include <QVector>
#include <QWidget>

namespace TrafficMonitor {

class RoadView : public QWidget
{
public:
    explicit RoadView(QWidget *parent = nullptr);

    void setTargets(const QVector<RadarTarget> &targets);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<RadarTarget> m_targets;
};

} // namespace TrafficMonitor
