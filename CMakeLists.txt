cmake_minimum_required(VERSION 3.16)

project(particleGravity LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(particleGravity
    src/main.cpp
    src/Renderer.cpp
    src/Renderer.h
)

target_link_libraries(particleGravity PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
