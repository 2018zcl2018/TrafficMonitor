QT += core

CONFIG += c++11 console
CONFIG -= app_bundle
TEMPLATE = app
TARGET = protocol_tests

INCLUDEPATH += ../src

SOURCES += \
    protocol_tests.cpp \
    ../src/protocol/frameparser.cpp \
    ../src/protocol/radarframe.cpp

HEADERS += \
    ../src/protocol/frameparser.h \
    ../src/protocol/radarframe.h
