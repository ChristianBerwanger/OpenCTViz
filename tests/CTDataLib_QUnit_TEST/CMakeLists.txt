cmake_minimum_required(VERSION 3.28)
project(CTDataLib_QUnit_Test VERSION 0.1 LANGUAGES CXX)
find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        Test
        REQUIRED)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
enable_testing(true)
add_executable(CTDataLib_QUnit_Test tst_ctdatasetunittest.cpp)
add_test(CTDataLib_QUnit_Test CTDataLibQTestClass)
add_dependencies(CTDataLib_QUnit_Test CTDataLib)
target_link_libraries(CTDataLib_QUnit_Test
        Qt::Core
        Qt::Test
        Qt::Widgets
        CTDataLib)
