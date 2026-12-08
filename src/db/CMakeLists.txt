cmake_minimum_required(VERSION 3.16)
project(DatabaseModule LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
if(MSVC)
    add_compile_options(/utf-8)   # sources en UTF-8 (accents)
endif()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Sql Test)
if(QT_VERSION_MAJOR EQUAL 5)
    set(CMAKE_CXX_STANDARD 11)      # meme standard que le .pro de l'application
else()
    set(CMAKE_CXX_STANDARD 17)
endif()
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Sql Test)

add_executable(tst_databasemanager
    tst_databasemanager.cpp databasemanager.cpp databasemanager.h dbmodels.h)
target_link_libraries(tst_databasemanager PRIVATE
    Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Sql Qt${QT_VERSION_MAJOR}::Test)
enable_testing()
add_test(NAME tst_databasemanager COMMAND tst_databasemanager)
