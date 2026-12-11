cmake_minimum_required(VERSION 3.10)
project(CashfloodTests LANGUAGES CXX)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Sql Test Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Sql Test Widgets)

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

include_directories(../backend ../src/db ../frontend ../CaShfl00d)
set(LIBS Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Sql Qt${QT_VERSION_MAJOR}::Test)
set(WIDGET_LIBS ${LIBS} Qt${QT_VERSION_MAJOR}::Widgets)

add_executable(tst_databasemanager ../src/db/tst_databasemanager.cpp ../src/db/databasemanager.cpp)
target_link_libraries(tst_databasemanager PRIVATE ${LIBS})

add_executable(tst_financecontroller tst_financecontroller.cpp
    ../backend/FinanceController.cpp ../src/db/databasemanager.cpp)
target_link_libraries(tst_financecontroller PRIVATE ${LIBS})

add_executable(tst_importexport tst_importexport.cpp ../backend/ImportExportService.cpp
    ../backend/FinanceController.cpp ../src/db/databasemanager.cpp)
target_link_libraries(tst_importexport PRIVATE ${LIBS})

add_executable(tst_mainwindow tst_mainwindow.cpp ../CaShfl00d/mainwindow.cpp
    ../backend/FinanceController.cpp ../backend/ImportExportService.cpp ../src/db/databasemanager.cpp
    ../frontend/actions.cpp ../frontend/dialogs.cpp ../frontend/manuel.cpp ../frontend/pages_a.cpp ../frontend/pages_b.cpp ../frontend/theme.cpp
    ../frontend/pages.h ../frontend/pagebase.h)   # en-tetes a moc (pas de .cpp du meme nom)
target_link_libraries(tst_mainwindow PRIVATE ${WIDGET_LIBS})

enable_testing()
add_test(NAME tst_databasemanager COMMAND tst_databasemanager)
add_test(NAME tst_financecontroller COMMAND tst_financecontroller)
add_test(NAME tst_importexport COMMAND tst_importexport)
add_test(NAME tst_mainwindow COMMAND tst_mainwindow)
