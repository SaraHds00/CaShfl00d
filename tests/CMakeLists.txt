cmake_minimum_required(VERSION 3.10)
project(CashfloodTests LANGUAGES CXX)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Sql Test)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Sql Test)

if(QT_VERSION_MAJOR EQUAL 5)
    set(CMAKE_CXX_STANDARD 11)      # meme standard que le .pro de l'application
else()
    set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()

include_directories(../backend ../src/db)
set(LIBS Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Sql Qt${QT_VERSION_MAJOR}::Test)

add_executable(tst_databasemanager ../src/db/tst_databasemanager.cpp ../src/db/databasemanager.cpp)
target_link_libraries(tst_databasemanager PRIVATE ${LIBS})

add_executable(tst_financecontroller tst_financecontroller.cpp
    ../backend/FinanceController.cpp ../src/db/databasemanager.cpp)
target_link_libraries(tst_financecontroller PRIVATE ${LIBS})

enable_testing()
add_test(NAME tst_databasemanager COMMAND tst_databasemanager)
add_test(NAME tst_financecontroller COMMAND tst_financecontroller)
