cmake_minimum_required(VERSION 3.28)
project(OpenCTViz)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native")

find_package(OpenMP REQUIRED)
if (OPENMP_FOUND)
    set (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
    set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
    set (CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_EXE_LINKER_FLAGS}")
endif()
find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        REQUIRED)
add_executable(OpenCTViz main.cpp
        src/ui/ui_mainwindow.h
        src/ui/mainwindow.cpp
        src/ui/mainwindow.h
        src/ui/ctimageviewer.cpp
        src/ui/ctimageviewer.h
)

add_subdirectory("lib/CTDataLib")
include_directories(${CMAKE_PROJECT_DIR} lib/CTDataLib)
add_dependencies(OpenCTViz CTDataLib)

#add_subdirectory("lib/googletest")
#include_directories(${CMAKE_PROJECT_DIR} lib/googletest/googletest/include)

add_subdirectory("tests/CTDataLib_QUnit_TEST")
#add_subdirectory("tests/CTDataLib_GTest_UNIT_TEST")
target_link_libraries(OpenCTViz
        Qt::Core
        Qt::Gui
        Qt::Widgets
        CTDataLib
        )
