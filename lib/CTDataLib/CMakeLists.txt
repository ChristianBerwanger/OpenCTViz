cmake_minimum_required(VERSION 3.28)
project(CTDataLib VERSION 0.1 LANGUAGES CXX)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
set(PROJECT_SOURCES
        CTDataset.h
        CTDataset.cpp
)
include_directories(../eigen)
add_library(CTDataLib SHARED ${PROJECT_SOURCES})
add_definitions( -DCTDATALIB_EXPORT -DNOMINMAX )
target_link_libraries(CTDataLib
        PRIVATE Qt${QT_VERSION_MAJOR}::Widgets
)
