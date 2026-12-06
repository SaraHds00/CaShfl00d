#include <QComboBox>
#include <QTextBrowser>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QRegularExpression>
#include <QTableWidget>
#include <QtTest>

#include "demoprototype.h"
#include "mainwindow.h"
#include "manuel.h"
#include "theme.h"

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

    void exempleDuPrototypeReproduitLesChiffres()
    {
        MainWindow w(":memory:");
        w.show();
        FinanceController *c = w.controleur();
        QVERIFY(DemoPrototype::charger(c));

        QCOMPARE(c->getComptes().size(), 3);
        QCOMPARE(c->calculerSoldeTotal(), 198000.0);                                    // patrimoine du prototype
        const BilanPeriode b = c->calculerBilanMois(DemoPrototype::annee(), DemoPrototype::mois());
        QCOMPARE(b.totalRevenus, 75000.0);
        QCOMPARE(b.totalDepenses, 60500.0);
        int alertes = 0;
        const QVector<EtatBudget> etats = c->calculerEtatsBudgetsMois(DemoPrototype::annee(), DemoPrototype::mois());
        for (const EtatBudget &e : etats)
            if (e.plafondMensuel > 0 && e.statut != "normal") ++alertes;
        QCOMPARE(alertes, 1);                                                           // Loisirs a 93 %

        QLabel *patrimoine = w.findChild<QLabel *>("valeurPatrimoine");
        QVERIFY(patrimoine);
        QVERIFY(QString(patrimoine->text()).remove(QRegularExpression("\\D")).startsWith("198000"));
        QListWidget *comptes = w.findChild<QListWidget *>("listeComptes");
        QCOMPARE(comptes->count(), 3);

        for (int i = 0; i < 6; ++i) { w.afficherPage(i); QCoreApplication::processEvents(); }
    }

    void manuelDetailleEtCoherentAvecLInterface()
    {
        const QString html = ManuelUtilisation::html();
        QVERIFY(html.size() > 8000);                                     // manuel detaille
        for (const char *mot : { "Barre latérale", "Barre d'outils", "Zone principale", "Barre d'état", "Premiers pas",
                                 "Tableau de bord", "Transactions", "Comptes", "Récurrences", "Données", "Importer", "Mode Sombre" })
            QVERIFY2(html.contains(QString::fromUtf8(mot)), mot);
        QTextBrowser lecteur;
        lecteur.setHtml(html);
        QVERIFY(lecteur.toPlainText().contains("Manuel d'utilisation de Ca$hfl00d"));
        lecteur.scrollToAnchor("pages");                                 // le sommaire pointe vers des ancres existantes
    }

    void themeSombreEtAccent()
    {
        MainWindow w(":memory:");
        w.show();
        QVERIFY(!Theme::estSombre());
        QVERIFY(w.styleSheet().contains("#059669"));                     // accent par defaut (vert du prototype)

        w.definirTheme(true);
        QVERIFY(Theme::estSombre());
        QVERIFY(w.styleSheet().contains("#0f172a"));                     // fond sombre
        QPushButton *bouton = w.findChild<QPushButton *>("boutonTheme");
        QVERIFY(bouton);
        QVERIFY(bouton->text().contains("Clair"));                       // propose de revenir au clair

        w.definirAccent("#d97706");
        QVERIFY(w.styleSheet().contains("#d97706"));
        QVERIFY(!w.styleSheet().contains("@"));                          // aucun jeton non remplace

        bouton->click();                                                 // bascule vers le clair
        QVERIFY(!Theme::estSombre());
        QVERIFY(bouton->text().contains("Sombre"));
        w.definirAccent(QString());
        QVERIFY(w.styleSheet().contains("#059669"));
        for (int i = 0; i < 6; ++i) { w.afficherPage(i); QCoreApplication::processEvents(); }
    }

    void pageTransactionsSuitLaPeriodeGlobale()
    {
        MainWindow w(":memory:");
        w.show();
        QVERIFY(DemoPrototype::charger(w.controleur()));
        for (QComboBox *cb : w.findChildren<QComboBox *>()) {            // selecteurs de la barre d'outils
            if (cb->count() == 12) cb->setCurrentIndex(DemoPrototype::mois() - 1);
            else if (cb->findData(DemoPrototype::annee()) >= 0 && cb->count() < 12) cb->setCurrentIndex(cb->findData(DemoPrototype::annee()));
        }
        w.afficherPage(1);
        QCoreApplication::processEvents();
        QTableWidget *table = nullptr;
        for (QTableWidget *tw : w.findChildren<QTableWidget *>())
            if (tw->columnCount() == 7 && tw->isVisible()) table = tw;
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 5);                                  // les 5 operations de novembre 2026
    }
};

QTEST_MAIN(TstMainWindow)
#include "tst_mainwindow.moc"
