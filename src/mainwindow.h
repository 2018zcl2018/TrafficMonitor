#pragma once

#include "network/udpreceiver.h"
#include "protocol/frameparser.h"

#include <QHash>
#include <QMainWindow>
#include <QQueue>

class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QTimer;

namespace TrafficMonitor {

class RoadView;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr, quint16 autoListenPort = 0);
    ~MainWindow() override;

private:
    struct VehicleTrack
    {
        RadarTarget target;
        qint64 lastSeenMs = 0;
    };

    struct PendingTarget
    {
        RadarTarget target;
        qint64 receivedAtMs = 0;
    };

    void setListening(bool listening);
    void appendTarget(const PendingTarget &pending);
    void updateStatistics();
    void exportCsv();
    void refreshRoadView();
    void expireOldTracks();
    void flushPendingUpdates();

    UdpReceiver m_receiver;
    FrameParser m_parser;
    QHash<int, VehicleTrack> m_tracks;
    QQueue<PendingTarget> m_pendingTargets;
    RoadView *m_roadView = nullptr;
    QTimer *m_trackExpiryTimer = nullptr;
    QTimer *m_uiUpdateTimer = nullptr;
    QLineEdit *m_portEdit = nullptr;
    QPushButton *m_toggleButton = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_frameCountLabel = nullptr;
    QLabel *m_targetCountLabel = nullptr;
    QLabel *m_invalidCountLabel = nullptr;
    QLabel *m_byteCountLabel = nullptr;
    QLabel *m_droppedTargetLabel = nullptr;
    quint64 m_frameCount = 0;
    quint64 m_targetCount = 0;
    quint64 m_droppedUiTargets = 0;
    bool m_roadViewDirty = false;
    bool m_statisticsDirty = false;
};

} // namespace TrafficMonitor
