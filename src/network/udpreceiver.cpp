#include "network/udpreceiver.h"

#include <QHostAddress>

namespace TrafficMonitor {

UdpReceiver::UdpReceiver(QObject *parent)
    : QObject(parent)
{
    connect(&m_socket, &QUdpSocket::readyRead,
            this, &UdpReceiver::readPendingDatagrams);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(&m_socket, &QUdpSocket::errorOccurred,
            this, [this](QAbstractSocket::SocketError) {
                emit socketError(m_socket.errorString());
            });
#else
    connect(&m_socket, QOverload<QAbstractSocket::SocketError>::of(&QUdpSocket::error),
            this, [this](QAbstractSocket::SocketError) {
                emit socketError(m_socket.errorString());
            });
#endif
}

bool UdpReceiver::start(quint16 port, QString *error)
{
    if (m_socket.state() != QAbstractSocket::UnconnectedState)
        stop();

    m_bytesReceived = 0;
    if (m_socket.bind(QHostAddress::AnyIPv4, port)) {
        return true;
    }

    if (error != nullptr)
        *error = m_socket.errorString();
    return false;
}

void UdpReceiver::stop()
{
    m_socket.close();
}

bool UdpReceiver::isRunning() const
{
    return m_socket.state() == QAbstractSocket::BoundState;
}

void UdpReceiver::readPendingDatagrams()
{
    while (m_socket.hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(static_cast<int>(m_socket.pendingDatagramSize()));
        const qint64 received = m_socket.readDatagram(datagram.data(), datagram.size());
        if (received < 0) {
            emit socketError(m_socket.errorString());
            continue;
        }

        datagram.resize(static_cast<int>(received));
        m_bytesReceived += static_cast<quint64>(received);
        emit datagramReceived(datagram);
    }
}

} // namespace TrafficMonitor
