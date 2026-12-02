# Pour un projet qmake (.pro) : ajouter  include(cashfl00d_db.pri)
QT += sql
HEADERS += $$PWD/databasemanager.h $$PWD/dbmodels.h
SOURCES += $$PWD/databasemanager.cpp
