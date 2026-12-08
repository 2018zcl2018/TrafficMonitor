cmake_minimum_required(VERSION 3.16)

project(TrafficMonitor VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 QUIET COMPONENTS Core Widgets Network)
if(Qt6_FOUND)
    set(QT_VERSION_MAJOR 6)
else()
    find_package(Qt5 REQUIRED COMPONENTS Core Widgets Network)
    set(QT_VERSION_MAJOR 5)
endif()

add_library(traffic_protocol
    src/protocol/radarframe.cpp
    src/protocol/radarframe.h
    src/protocol/frameparser.cpp
    src/protocol/frameparser.h
)
target_link_libraries(traffic_protocol PUBLIC Qt${QT_VERSION_MAJOR}::Core)
target_include_directories(traffic_protocol PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(TrafficMonitor
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/roadview.cpp
    src/roadview.h
    src/network/udpreceiver.cpp
    src/network/udpreceiver.h
)
target_link_libraries(TrafficMonitor PRIVATE
    traffic_protocol
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)

if(MSVC)
    target_compile_options(traffic_protocol PRIVATE /utf-8)
    target_compile_options(TrafficMonitor PRIVATE /utf-8)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(protocol_tests tests/protocol_tests.cpp)
    target_link_libraries(protocol_tests PRIVATE traffic_protocol)
    add_test(NAME protocol_tests COMMAND protocol_tests)
endif()
