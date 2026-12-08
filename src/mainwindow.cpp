#include "mainwindow.h"
#include "roadview.h"

#include <QDateTime>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace TrafficMonitor {
namespace {

const int MaximumVisibleRows = 2000;
const int MaximumPendingTargets = 2000;

QString csvField(const QString &value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QStringLiteral("\"") + escaped + QStringLiteral("\"");
}

} // namespace

MainWindow::MainWindow(QWidget *parent, quint16 autoListenPort)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("交通流量雷达监测仿真"));
    resize(1280, 800);

    QWidget *central = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(central);

    QHBoxLayout *controls = new QHBoxLayout;
    controls->addWidget(new QLabel(QStringLiteral("UDP 监听端口："), central));
    m_portEdit = new QLineEdit(QStringLiteral("5000"), central);
    m_portEdit->setMaximumWidth(100);
    controls->addWidget(m_portEdit);

    m_toggleButton = new QPushButton(QStringLiteral("开始监听"), central);
    controls->addWidget(m_toggleButton);
    QPushButton *exportButton = new QPushButton(QStringLiteral("导出 CSV"), central);
    controls->addWidget(exportButton);
    controls->addStretch();
    m_statusLabel = new QLabel(QStringLiteral("未监听"), central);
    controls->addWidget(m_statusLabel);
    layout->addLayout(controls);

    QHBoxLayout *statistics = new QHBoxLayout;
    m_frameCountLabel = new QLabel(central);
    m_targetCountLabel = new QLabel(central);
    m_invalidCountLabel = new QLabel(central);
    m_byteCountLabel = new QLabel(central);
    m_droppedTargetLabel = new QLabel(central);
    statistics->addWidget(m_frameCountLabel);
    statistics->addWidget(m_targetCountLabel);
    statistics->addWidget(m_invalidCountLabel);
    statistics->addWidget(m_byteCountLabel);
    statistics->addWidget(m_droppedTargetLabel);
    statistics->addStretch();
    layout->addLayout(statistics);

    m_roadView = new RoadView(central);
    layout->addWidget(m_roadView);

    m_table = new QTableWidget(0, 11, central);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("接收时间"), QStringLiteral("目标 ID"),
        QStringLiteral("长度 (m)"), QStringLiteral("宽度 (m)"),
        QStringLiteral("纵向距离原始值"), QStringLiteral("横向距离原始值"),
        QStringLiteral("纵向速度原始值"), QStringLiteral("横向速度原始值"),
        QStringLiteral("动态属性原始值"), QStringLiteral("RCS 原始值"),
        QStringLiteral("完整帧 (HEX)")
    });
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(true);
    QHeaderView *header = m_table->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Interactive);
    const int columnWidths[] = {160, 65, 75, 75, 110, 110, 110, 110, 110, 95, 250};
    for (int column = 0; column < m_table->columnCount(); ++column)
        m_table->setColumnWidth(column, columnWidths[column]);
    header->setStretchLastSection(true);
    layout->addWidget(m_table);

    QLabel *notice = new QLabel(
        QStringLiteral("距离、速度、动态属性及 RCS 当前按协议原始编码显示；协议未提供工程量换算和属性枚举定义。"),
        central);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    setCentralWidget(central);

    connect(m_toggleButton, &QPushButton::clicked, this, [this]() {
        setListening(!m_receiver.isRunning());
    });
    connect(exportButton, &QPushButton::clicked, this, &MainWindow::exportCsv);
    connect(m_portEdit, &QLineEdit::returnPressed, this, [this]() {
        if (m_receiver.isRunning())
            setListening(false);
        setListening(true);
    });
    connect(&m_receiver, &UdpReceiver::datagramReceived, this, [this](const QByteArray &bytes) {
        const QVector<RadarTarget> targets = m_parser.feedDatagram(bytes);
        ++m_frameCount;
        m_targetCount += static_cast<quint64>(targets.size());
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        for (const RadarTarget &target : targets) {
            if (m_pendingTargets.size() >= MaximumPendingTargets) {
                m_pendingTargets.dequeue();
                ++m_droppedUiTargets;
            }
            PendingTarget pending;
            pending.target = target;
            pending.receivedAtMs = now;
            m_pendingTargets.enqueue(pending);
            VehicleTrack track;
            track.target = target;
            track.lastSeenMs = now;
            m_tracks.insert(static_cast<int>(target.id), track);
        }
        if (!targets.isEmpty())
            m_roadViewDirty = true;
        m_statisticsDirty = true;
    });
    connect(&m_receiver, &UdpReceiver::socketError, this, [this](const QString &message) {
        m_statusLabel->setText(QStringLiteral("接收错误：%1").arg(message));
    });

    updateStatistics();
    m_trackExpiryTimer = new QTimer(this);
    m_trackExpiryTimer->setInterval(1000);
    connect(m_trackExpiryTimer, &QTimer::timeout, this, [this]() { expireOldTracks(); });
    m_trackExpiryTimer->start();
    m_uiUpdateTimer = new QTimer(this);
    m_uiUpdateTimer->setInterval(100);
    connect(m_uiUpdateTimer, &QTimer::timeout, this, [this]() { flushPendingUpdates(); });
    m_uiUpdateTimer->start();
    if (autoListenPort != 0) {
        m_portEdit->setText(QString::number(autoListenPort));
        QTimer::singleShot(0, this, [this]() { setListening(true); });
    }
}

MainWindow::~MainWindow()
{
    m_receiver.stop();
}

void MainWindow::setListening(bool listening)
{
    if (!listening) {
        m_receiver.stop();
        m_statusLabel->setText(QStringLiteral("未监听"));
        m_toggleButton->setText(QStringLiteral("开始监听"));
        m_portEdit->setEnabled(true);
        return;
    }

    bool ok = false;
    const uint port = m_portEdit->text().toUInt(&ok);
    if (!ok || port == 0 || port > 65535) {
        QMessageBox::warning(this, QStringLiteral("端口无效"),
                             QStringLiteral("请输入 1 到 65535 之间的 UDP 端口号。"));
        return;
    }

    QString error;
    if (!m_receiver.start(static_cast<quint16>(port), &error)) {
        QMessageBox::critical(this, QStringLiteral("监听失败"), error);
        return;
    }

    m_parser.reset();
    m_frameCount = 0;
    m_targetCount = 0;
    m_droppedUiTargets = 0;
    m_pendingTargets.clear();
    m_table->setRowCount(0);
    m_tracks.clear();
    m_roadViewDirty = false;
    m_statisticsDirty = false;
    refreshRoadView();
    m_statusLabel->setText(QStringLiteral("监听中：0.0.0.0:%1").arg(port));
    m_toggleButton->setText(QStringLiteral("停止监听"));
    m_portEdit->setEnabled(false);
    updateStatistics();
}

void MainWindow::appendTarget(const PendingTarget &pending)
{
    const RadarTarget &target = pending.target;
    const int row = m_table->rowCount();
    m_table->insertRow(row);
    const QStringList values = {
        QDateTime::fromMSecsSinceEpoch(pending.receivedAtMs).toString(Qt::ISODateWithMs),
        QString::number(target.id),
        QString::number(target.lengthMeters),
        QString::number(target.widthMeters),
        QString::number(target.longitudinalDistanceRaw),
        QString::number(target.lateralDistanceRaw),
        QString::number(target.longitudinalVelocityRaw),
        QString::number(target.lateralVelocityRaw),
        QString::number(target.dynamicPropertyRaw),
        QString::number(target.rcsRaw),
        QString::fromLatin1(target.frame.toHex(' ').toUpper())
    };
    for (int column = 0; column < values.size(); ++column)
        m_table->setItem(row, column, new QTableWidgetItem(values.at(column)));
}

void MainWindow::updateStatistics()
{
    m_frameCountLabel->setText(QStringLiteral("收到数据报：%1").arg(m_frameCount));
    m_targetCountLabel->setText(QStringLiteral("有效目标帧：%1").arg(m_targetCount));
    m_invalidCountLabel->setText(QStringLiteral("无效帧：%1").arg(m_parser.invalidFrameCount()));
    m_byteCountLabel->setText(QStringLiteral("接收字节：%1").arg(m_receiver.bytesReceived()));
    m_droppedTargetLabel->setText(QStringLiteral("界面过载丢弃：%1").arg(m_droppedUiTargets));
    m_statisticsDirty = false;
}

void MainWindow::refreshRoadView()
{
    QVector<RadarTarget> targets;
    targets.reserve(m_tracks.size());
    for (auto it = m_tracks.constBegin(); it != m_tracks.constEnd(); ++it)
        targets.append(it.value().target);
    m_roadView->setTargets(targets);
}

void MainWindow::expireOldTracks()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    bool changed = false;
    auto it = m_tracks.begin();
    while (it != m_tracks.end()) {
        if (now - it.value().lastSeenMs > 3000) {
            it = m_tracks.erase(it);
            changed = true;
        } else {
            ++it;
        }
    }
    if (changed)
        m_roadViewDirty = true;
}

void MainWindow::flushPendingUpdates()
{
    if (m_pendingTargets.isEmpty() && !m_roadViewDirty && !m_statisticsDirty)
        return;

    const int pendingCount = m_pendingTargets.size();
    const int rowsToRemove = qMax(0, m_table->rowCount() + pendingCount - MaximumVisibleRows);
    m_table->setUpdatesEnabled(false);
    for (int row = 0; row < rowsToRemove; ++row)
        m_table->removeRow(0);
    while (!m_pendingTargets.isEmpty())
        appendTarget(m_pendingTargets.dequeue());
    m_table->setUpdatesEnabled(true);

    if (pendingCount > 0)
        m_table->scrollToBottom();
    if (m_roadViewDirty) {
        refreshRoadView();
        m_roadViewDirty = false;
    }
    if (m_statisticsDirty)
        updateStatistics();
}

void MainWindow::exportCsv()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出目标记录"), QStringLiteral("radar_targets.csv"),
        QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty())
        return;

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, QStringLiteral("导出失败"), file.errorString());
        return;
    }

    QStringList header;
    for (int column = 0; column < m_table->columnCount(); ++column)
        header.append(csvField(m_table->horizontalHeaderItem(column)->text()));
    if (file.write((header.join(QLatin1Char(',')) + QLatin1Char('\n')).toUtf8()) < 0) {
        QMessageBox::critical(this, QStringLiteral("导出失败"), file.errorString());
        return;
    }

    for (int row = 0; row < m_table->rowCount(); ++row) {
        QStringList fields;
        for (int column = 0; column < m_table->columnCount(); ++column) {
            const QTableWidgetItem *item = m_table->item(row, column);
            fields.append(csvField(item == nullptr ? QString() : item->text()));
        }
        if (file.write((fields.join(QLatin1Char(',')) + QLatin1Char('\n')).toUtf8()) < 0) {
            QMessageBox::critical(this, QStringLiteral("导出失败"), file.errorString());
            return;
        }
    }

    if (!file.commit()) {
        QMessageBox::critical(this, QStringLiteral("导出失败"), file.errorString());
        return;
    }
    statusBar()->showMessage(QStringLiteral("CSV 已导出（当前界面最多保留 2000 条记录）"), 5000);
}

} // namespace TrafficMonitor
