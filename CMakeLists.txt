cmake_minimum_required(VERSION 3.10)
project(asteroid-power VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Qml Quick)
find_package(AsteroidApp REQUIRED)

add_executable(asteroid-power
    src/main.cpp
    src/resources.qrc
)

target_link_libraries(asteroid-power
    PRIVATE
    AsteroidApp
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
)
