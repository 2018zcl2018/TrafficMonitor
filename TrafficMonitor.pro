QT += core gui network widgets

CONFIG += c++11
TEMPLATE = app
TARGET = TrafficMonitor

INCLUDEPATH += src

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/roadview.cpp \
    src/network/udpreceiver.cpp \
    src/protocol/frameparser.cpp \
    src/protocol/radarframe.cpp

HEADERS += \
    src/mainwindow.h \
    src/roadview.h \
    src/network/udpreceiver.h \
    src/protocol/frameparser.h \
    src/protocol/radarframe.h
