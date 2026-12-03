#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    // Necessaires pour que la base soit rangee dans un dossier propre a l'application.
    QCoreApplication::setOrganizationName(QStringLiteral("Cashfl00d"));
    QCoreApplication::setApplicationName(QStringLiteral("Cashfl00d"));

    MainWindow w;
    w.show();
    return a.exec();
}
