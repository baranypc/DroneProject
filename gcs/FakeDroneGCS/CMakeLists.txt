cmake_minimum_required(VERSION 3.21)

project(FakeDroneGCS
    VERSION 0.3
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Network
    Widgets

    Qml
    Quick
    QuickWidgets

    Location
    Positioning
)

qt_standard_project_setup()

qt_add_executable(FakeDroneGCS
    src/main.cpp

    src/MainWindow.hpp
    src/MainWindow.cpp

    src/MavlinkClient.hpp
    src/MavlinkClient.cpp

    src/MapBridge.hpp
    src/MapBridge.cpp
)

target_include_directories(FakeDroneGCS PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/mavlink
)

qt_add_resources(
    FakeDroneGCS
    "qml_resources"

    PREFIX "/"

    FILES
        qml/DroneMap.qml
)

target_link_libraries(FakeDroneGCS PRIVATE
    Qt6::Core
    Qt6::Network
    Qt6::Widgets

    Qt6::Qml
    Qt6::Quick
    Qt6::QuickWidgets

    Qt6::Location
    Qt6::Positioning
)