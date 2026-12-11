QT       += core gui sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11
INCLUDEPATH += ../backend ../src/db ../frontend

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    ../backend/FinanceController.cpp \
    ../backend/ImportExportService.cpp \
    ../src/db/databasemanager.cpp \
    ../frontend/actions.cpp \
    ../frontend/dialogs.cpp \
    ../frontend/manuel.cpp \
    ../frontend/pages_a.cpp \
    ../frontend/pages_b.cpp \
    ../frontend/theme.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    ../backend/FinanceController.h \
    ../backend/ImportExportService.h \
    ../backend/Models.h \
    ../src/db/databasemanager.h \
    ../src/db/dbmodels.h \
    ../frontend/actions.h \
    ../frontend/demoprototype.h \
    ../frontend/dialogs.h \
    ../frontend/manuel.h \
    ../frontend/format.h \
    ../frontend/pagebase.h \
    ../frontend/pages.h \
    ../frontend/theme.h \
    ../frontend/ui_helpers.h \
    mainwindow.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
