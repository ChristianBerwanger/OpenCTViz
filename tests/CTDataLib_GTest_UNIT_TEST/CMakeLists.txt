cmake_minimum_required(VERSION 3.28)
project(CTDataLib_GTest_UNIT_TEST VERSION 0.1 LANGUAGES CXX)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
enable_testing(true)
add_executable(CTDataLib_GTest_UNIT_TEST tst_ctdatasetunittest.cpp)
add_test(CTDataLib_GTest_UNIT_TEST CTDataLibQTestClass)
add_dependencies(CTDataLib_GTest_UNIT_TEST CTDataLib)
target_link_libraries(CTDataLib_GTest_UNIT_TEST
        PRIVATE GTest::gtest
        GTest::gtest_main
        CTDataLib)
