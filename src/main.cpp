#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("TrafficMonitor"));
    app.setApplicationVersion(QStringLiteral("1.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("80 GHz 交通流量雷达监测"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption listenOption(
        QStringList() << QStringLiteral("l") << QStringLiteral("listen"),
        QStringLiteral("启动时自动监听指定 UDP 端口。"),
        QStringLiteral("port"));
    parser.addOption(listenOption);
    parser.process(app);

    quint16 listenPort = 0;
    if (parser.isSet(listenOption)) {
        bool ok = false;
        const uint port = parser.value(listenOption).toUInt(&ok);
        if (!ok || port == 0 || port > 65535) {
            qCritical() << "Invalid UDP port:" << parser.value(listenOption);
            return 2;
        }
        listenPort = static_cast<quint16>(port);
    }

    TrafficMonitor::MainWindow window(nullptr, listenPort);
    window.show();
    return app.exec();
}
