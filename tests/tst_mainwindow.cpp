#include <QListWidget>
#include <QTableWidget>
#include <QtTest>

#include "mainwindow.h"

// Test de fumee de l'interface : la fenetre se construit, chaque page s'affiche
// et une modification de donnees rafraichit bien la barre laterale.
class TstMainWindow : public QObject
{
    Q_OBJECT
private slots:
    void fenetreSeConstruitEtRafraichit()
    {
        MainWindow w(":memory:");
        w.show();
        FinanceController *c = w.controleur();
        QVERIFY(c->baseOuverte());

        QListWidget *comptes = w.findChild<QListWidget *>("listeComptes");
        QListWidget *menu = w.findChild<QListWidget *>("menu");
        QVERIFY(comptes && menu);
        QCOMPARE(menu->count(), 6);
        QCOMPARE(comptes->count(), 0);

        QVERIFY(c->chargerDonneesDemo(QDate::currentDate().year()));       // emet donneesActualisees()
        QCOMPARE(comptes->count(), 3);                                      // la barre laterale s'est mise a jour

        for (int i = 0; i < menu->count(); ++i) {                           // aucune page ne plante
            w.afficherPage(i);
            QCoreApplication::processEvents();
        }

        Compte nouveau;
        nouveau.nom = "Banque test";
        QVERIFY(c->ajouterCompte(nouveau) > 0);
        QCOMPARE(comptes->count(), 4);
        QVERIFY(c->reinitialiserDonnees());
        QCOMPARE(comptes->count(), 0);
    }

    void tableDesTransactionsSuitLesFiltres()
    {
        MainWindow w(":memory:");
        w.show();
        FinanceController *c = w.controleur();
        Compte a; a.nom = "A";
        const int id = c->ajouterCompte(a);
        Transaction t; t.compteId = id; t.type = TypeTransaction::Depense; t.montant = 500;
        t.date = QDate::currentDate(); t.description = "Cafe";
        QVERIFY(c->ajouterTransaction(t));
        w.afficherPage(1);
        QCoreApplication::processEvents();
        QTableWidget *table = nullptr;
        for (QTableWidget *tw : w.findChildren<QTableWidget *>())
            if (tw->columnCount() == 7 && tw->isVisible()) table = tw;
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 1);
    }
};

QTEST_MAIN(TstMainWindow)
#include "tst_mainwindow.moc"
