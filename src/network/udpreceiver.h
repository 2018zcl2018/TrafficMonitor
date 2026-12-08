#pragma once

#include <QByteArray>
#include <QObject>
#include <QUdpSocket>

namespace TrafficMonitor {

class UdpReceiver : public QObject
{
    Q_OBJECT

public:
    explicit UdpReceiver(QObject *parent = nullptr);

    bool start(quint16 port, QString *error = nullptr);
    void stop();
    bool isRunning() const;
    quint64 bytesReceived() const { return m_bytesReceived; }

signals:
    void datagramReceived(const QByteArray &datagram);
    void socketError(const QString &message);

private slots:
    void readPendingDatagrams();

private:
    QUdpSocket m_socket;
    quint64 m_bytesReceived = 0;
};

} // namespace TrafficMonitor
