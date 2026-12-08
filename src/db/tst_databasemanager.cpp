#include <QElapsedTimer>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "databasemanager.h"

using namespace Db;

class TstDatabaseManager : public QObject
{
    Q_OBJECT

private:
    DatabaseManager *db = nullptr;

    int compte(const QString &nom, qint64 solde = 0)
    {
        Compte c; c.nom = nom; c.type = "Portefeuille"; c.soldeInitial = solde;
        return db->ajouterCompte(c);
    }
    int categorie(const QString &nom, qint64 plafond = 0)
    {
        Categorie c; c.nom = nom; c.plafondMensuel = plafond;
        return db->ajouterCategorie(c);
    }
    int tx(int compteId, int catId, const QString &type, qint64 montant,
           const QDate &date, const QString &desc = QString())
    {
        Transaction t; t.compteId = compteId; t.categorieId = catId; t.type = type;
        t.montant = montant; t.date = date; t.description = desc;
        return db->ajouterTransaction(t);
    }

private slots:
    void init()
    {
        db = new DatabaseManager;
        QVERIFY2(db->initialiserBase(":memory:"), qPrintable(db->derniereErreur()));
    }
    void cleanup() { delete db; db = nullptr; }

    // ------------------------------------------------------------------ schema
    void categoriesParDefaut()
    {
        QCOMPARE(db->listerCategories().size(), 9);
    }

    // ------------------------------------------------------------------ comptes
    void comptesCrudEtOrdre()
    {
        const int a = compte("A", 1000), b = compte("B"), c = compte("C");
        QVERIFY(a > 0 && b > 0 && c > 0);
        QList<Compte> l = db->listerComptes();
        QCOMPARE(l.size(), 3);
        QCOMPARE(l[0].ordreAffichage, 0);
        QCOMPARE(l[2].ordreAffichage, 2);

        QVERIFY(db->deplacerCompte(c, true));            // C monte : A, C, B
        l = db->listerComptes();
        QCOMPARE(l[1].id, c);
        QVERIFY(db->deplacerCompte(a, true));            // deja tout en haut : no-op
        QCOMPARE(db->listerComptes()[0].id, a);

        Compte x; QVERIFY(db->chargerCompte(a, x));
        x.nom = "A2"; x.soldeInitial = 5000;
        QVERIFY(db->modifierCompte(x));
        QCOMPARE(db->listerComptes()[0].nom, QString("A2"));

        QVERIFY(db->supprimerCompte(c));                 // ordre recompacte : 0,1
        l = db->listerComptes();
        QCOMPARE(l.size(), 2);
        QCOMPARE(l[0].ordreAffichage, 0);
        QCOMPARE(l[1].ordreAffichage, 1);
        QVERIFY(!db->supprimerCompte(9999));             // inexistant
    }

    void ordreInvalideRefuse()
    {
        const int a = compte("A"), b = compte("B");
        QVERIFY(!db->mettreAJourOrdreComptes({a}));            // incomplet
        QVERIFY(!db->mettreAJourOrdreComptes({a, a}));         // doublon
        QVERIFY(db->mettreAJourOrdreComptes({b, a}));
        QCOMPARE(db->listerComptes()[0].id, b);
    }

    void validationEtDoublons()
    {
        QSignalSpy spy(db, &DatabaseManager::erreur);
        QCOMPARE(compte("   "), -1);                           // nom vide
        QVERIFY(compte("Unique") > 0);
        QCOMPARE(compte("Unique"), -1);                        // doublon (UNIQUE)
        QVERIFY(db->derniereErreur().contains(QStringLiteral("existe d\u00e9j\u00e0")));
        QVERIFY(spy.count() >= 2);
    }

    void soldeEtPatrimoine()
    {
        const int a = compte("A", 10000), b = compte("B", 500);
        tx(a, 0, Ops::Revenu, 2000, QDate(2026, 1, 5));
        tx(a, 0, Ops::Depense, 300, QDate(2026, 1, 6));
        QCOMPARE(db->soldeActuel(a), qint64(11700));
        QCOMPARE(db->soldeActuel(b), qint64(500));
        QCOMPARE(db->patrimoineTotal(), qint64(12200));
    }

    // ------------------------------------------------------------ integrite
    void contraintesRefusees()
    {
        const int a = compte("A");
        QCOMPARE(tx(a, 0, Ops::Depense, 0, QDate(2026, 1, 1)), -1);      // montant nul
        QCOMPARE(tx(a, 0, Ops::Depense, -50, QDate(2026, 1, 1)), -1);    // montant negatif
        QCOMPARE(tx(a, 0, "bizarre", 50, QDate(2026, 1, 1)), -1);        // type invalide
        QCOMPARE(tx(a, 0, Ops::Depense, 50, QDate()), -1);               // date invalide
        QCOMPARE(tx(9999, 0, Ops::Depense, 50, QDate(2026, 1, 1)), -1);  // compte inexistant (cle etrangere)
        QVERIFY(db->derniereErreur().contains("inexistant"));
        QCOMPARE(tx(a, 9999, Ops::Depense, 50, QDate(2026, 1, 1)), -1);  // categorie inexistante
        TransactionRecurrente r;
        r.libelle = "x"; r.compteId = a; r.type = Ops::Depense; r.montant = 10;
        r.frequence = "quotidienne"; r.prochaineEcheance = QDate(2026, 1, 1);
        QCOMPARE(db->ajouterRecurrence(r), -1);                          // frequence inconnue
    }

    void cascadeEtSetNull()
    {
        const int a = compte("A"), b = compte("B");
        const int cat = categorie("Test");
        const int t1 = tx(a, cat, Ops::Depense, 100, QDate(2026, 2, 1));
        tx(b, cat, Ops::Depense, 200, QDate(2026, 2, 2));
        QCOMPARE(db->nombreTransactionsCompte(a), 1);

        QVERIFY(db->supprimerCategorie(cat));                 // transactions conservees, sans categorie
        Transaction t; QVERIFY(db->chargerTransaction(t1, t));
        QCOMPARE(t.categorieId, 0);
        QCOMPARE(db->rechercherTransactions(0, 0, 0, -1, "", "").size(), 2);

        QVERIFY(db->supprimerCompte(a));                      // CASCADE
        QVERIFY(!db->chargerTransaction(t1, t));
        QCOMPARE(db->dernieresTransactions(10).size(), 1);
    }

    void transactionImbriqueeEtRollback()
    {
        const int a = compte("A");
        QVERIFY(db->commencerTransaction());
        tx(a, 0, Ops::Depense, 10, QDate(2026, 3, 1));
        QVERIFY(db->commencerTransaction());                   // niveau interne
        tx(a, 0, Ops::Depense, 20, QDate(2026, 3, 2));
        QVERIFY(db->validerTransaction());
        db->annulerTransaction();                              // annulation du niveau externe
        QCOMPARE(db->dernieresTransactions(10).size(), 0);

        QVERIFY(db->commencerTransaction());
        tx(a, 0, Ops::Depense, 10, QDate(2026, 3, 1));
        QVERIFY(db->validerTransaction());
        QCOMPARE(db->dernieresTransactions(10).size(), 1);
    }

    // ---------------------------------------------------------------- recherche
    void rechercheFiltres()
    {
        const int a = compte("Momo"), b = compte("Cash");
        const int ali = categorie("Nourriture"), tr = categorie("Voyage");
        tx(a, ali, Ops::Depense, 1500, QDate(2026, 3, 10), "\u00c9picerie du coin");
        tx(a, tr,  Ops::Depense, 800,  QDate(2026, 3, 20), "Taxi");
        tx(b, ali, Ops::Depense, 2500, QDate(2026, 4, 2),  "Restaurant");
        tx(b, 0,   Ops::Revenu,  9000, QDate(2025, 3, 15), "Cadeau");

        QCOMPARE(db->rechercherTransactions(2026, 0, 0, 0, "", "").size(), 3);
        QCOMPARE(db->rechercherTransactions(2026, 3, 0, 0, "", "").size(), 2);
        QCOMPARE(db->rechercherTransactions(0, 3, 0, 0, "", "").size(), 3);          // mars, toutes annees
        QCOMPARE(db->rechercherTransactions(2026, 0, b, 0, "", "").size(), 1);
        QCOMPARE(db->rechercherTransactions(0, 0, 0, ali, "", "").size(), 2);
        QCOMPARE(db->rechercherTransactions(0, 0, 0, -1, "", "").size(), 1);         // sans categorie
        QCOMPARE(db->rechercherTransactions(0, 0, 0, 0, Ops::Revenu, "").size(), 1);

        // Mot-cle : insensible a la casse ET aux accents ; cherche aussi categorie/compte/montant.
        QCOMPARE(db->rechercherTransactions(0, 0, 0, 0, "", "epicerie").size(), 1);
        QCOMPARE(db->rechercherTransactions(0, 0, 0, 0, "", "\u00c9PICERIE").size(), 1);
        QCOMPARE(db->rechercherTransactions(0, 0, 0, 0, "", "nourriture").size(), 2);
        QCOMPARE(db->rechercherTransactions(0, 0, 0, 0, "", "cash restaurant").size(), 1);
        QCOMPARE(db->rechercherTransactions(0, 0, 0, 0, "", "2500").size(), 1);
        QCOMPARE(db->rechercherTransactions(0, 0, 0, 0, "", "%' OR 1=1 --").size(), 0); // injection inoperante

        // Tri : plus recent d'abord ; limite.
        const QList<Transaction> tous = db->rechercherTransactions(0, 0, 0, 0, "", "");
        QCOMPARE(tous.first().date, QDate(2026, 4, 2));
        QCOMPARE(tous.last().date, QDate(2025, 3, 15));
        QCOMPARE(db->dernieresTransactions(2).size(), 2);
        QCOMPARE(tous.first().compteNom, QString("Cash"));
        QCOMPARE(tous.first().categorieNom, QString("Nourriture"));
    }

    void filtreParPlageDeDates()
    {
        const int a = compte("A");
        tx(a, 0, Ops::Depense, 10, QDate(2026, 3, 1));
        tx(a, 0, Ops::Depense, 20, QDate(2026, 3, 15));
        tx(a, 0, Ops::Depense, 30, QDate(2026, 3, 31));
        tx(a, 0, Ops::Revenu,  500, QDate(2026, 4, 2));
        FiltreTransactions f;
        f.dateDebut = QDate(2026, 3, 15); f.dateFin = QDate(2026, 3, 31);     // bornes incluses
        QCOMPARE(db->rechercherTransactions(f).size(), 2);
        f.dateFin = QDate();                                                  // pas de borne haute
        QCOMPARE(db->rechercherTransactions(f).size(), 3);
        QCOMPARE(db->totauxPeriode(QDate(2026, 3, 1), QDate(2026, 3, 31)).depenses, qint64(60));
        QCOMPARE(db->totauxPeriode(QDate(), QDate()).revenus, qint64(500));   // global
        const QList<RepartitionCategorie> r = db->repartitionCategories(QDate(2026, 3, 10), QDate(2026, 3, 31));
        QCOMPARE(r.size(), 1);
        QCOMPARE(r[0].total, qint64(50));
    }

    // ------------------------------------------------------------------ agregats
    void bilanEtRepartition()
    {
        const int a = compte("A");
        const int ali = categorie("Nourriture"), tr = categorie("Voyage");
        tx(a, 0,   Ops::Revenu,  10000, QDate(2026, 1, 5));
        tx(a, ali, Ops::Depense, 3000,  QDate(2026, 1, 6));
        tx(a, tr,  Ops::Depense, 1000,  QDate(2026, 1, 7));
        tx(a, ali, Ops::Depense, 500,   QDate(2026, 12, 31));
        tx(a, ali, Ops::Depense, 999,   QDate(2027, 1, 1));    // hors annee

        const QVector<BilanMensuel> b = db->bilanAnnuel(2026);
        QCOMPARE(b.size(), 12);
        QCOMPARE(b[0].revenus, qint64(10000));
        QCOMPARE(b[0].depenses, qint64(4000));
        QCOMPARE(b[0].epargneNette(), qint64(6000));
        QCOMPARE(b[11].depenses, qint64(500));                 // borne 31 decembre incluse
        QCOMPARE(b[5].depenses, qint64(0));

        const QList<RepartitionCategorie> r = db->repartitionCategories(2026, 1);
        QCOMPARE(r.size(), 2);
        QCOMPARE(r[0].nom, QString("Nourriture"));
        QCOMPARE(r[0].total, qint64(3000));
        QCOMPARE(db->repartitionCategories(2026, 0).first().total, qint64(3500));

        QCOMPARE(db->depensesCategorieMois(ali, 2026, 1), qint64(3000));
        QCOMPARE(db->depensesCategorieMois(ali, 2026, 2), qint64(0));
        QCOMPARE(db->totauxPeriode(2026, 0).depenses, qint64(4500));
    }

    void budgetPlafond()
    {
        const int cat = categorie("Sorties", 20000);
        Categorie c; QVERIFY(db->chargerCategorie(cat, c));
        QCOMPARE(c.plafondMensuel, qint64(20000));
        QVERIFY(c.aUnPlafond());
        c.plafondMensuel = 0;                                  // retirer le plafond
        QVERIFY(db->modifierCategorie(c));
        QVERIFY(db->chargerCategorie(cat, c));
        QVERIFY(!c.aUnPlafond());
        Categorie neg; neg.nom = "Neg"; neg.plafondMensuel = -5;
        QCOMPARE(db->ajouterCategorie(neg), -1);
    }

    // --------------------------------------------------------------- recurrences
    void rattrapageEcheances()
    {
        const int a = compte("A");
        TransactionRecurrente r;
        r.libelle = "Loyer"; r.compteId = a; r.type = Ops::Depense; r.montant = 80000;
        r.frequence = Freq::Mensuelle; r.prochaineEcheance = QDate(2026, 1, 31);
        const int id = db->ajouterRecurrence(r);
        QVERIFY(id > 0);

        // App fermee longtemps : au 15 avril, janv/fev/mars doivent etre rattrapes.
        QCOMPARE(db->genererEcheancesDues(QDate(2026, 4, 15)), 3);
        const QList<Transaction> l = db->rechercherTransactions(2026, 0, 0, 0, "", "");
        QCOMPARE(l.size(), 3);
        QVERIFY(l[0].estRecurrente());
        QCOMPARE(l[0].date, QDate(2026, 3, 31));
        QCOMPARE(l[1].date, QDate(2026, 2, 28));               // fin de mois geree
        QCOMPARE(db->listerRecurrences().first().prochaineEcheance, QDate(2026, 4, 30));

        QCOMPARE(db->genererEcheancesDues(QDate(2026, 4, 15)), 0);   // idempotent
        QCOMPARE(db->dernieresTransactions(10).size(), 3);

        // Desactivee : rien n'est genere.
        TransactionRecurrente x = db->listerRecurrences().first();
        x.active = false;
        QVERIFY(db->modifierRecurrence(x));
        QCOMPARE(db->genererEcheancesDues(QDate(2027, 1, 1)), 0);

        // Supprimer la recurrence conserve l'historique.
        QVERIFY(db->supprimerRecurrence(id));
        QCOMPARE(db->dernieresTransactions(10).size(), 3);
        QVERIFY(!db->dernieresTransactions(10).first().estRecurrente());
    }

    void echeanceHebdomadaire()
    {
        const int a = compte("A");
        TransactionRecurrente r;
        r.libelle = "Tontine"; r.compteId = a; r.type = Ops::Depense; r.montant = 5000;
        r.frequence = Freq::Hebdomadaire; r.prochaineEcheance = QDate(2026, 5, 1);
        QVERIFY(db->ajouterRecurrence(r) > 0);
        QCOMPARE(db->genererEcheancesDues(QDate(2026, 5, 15)), 3);      // 1er, 8, 15 mai
        QCOMPARE(db->listerRecurrences().first().prochaineEcheance, QDate(2026, 5, 22));
    }

    // --------------------------------------------------------------- maintenance
    void reinitialisation()
    {
        const int a = compte("A", 100);
        const int cat = categorie("Perso");
        tx(a, cat, Ops::Depense, 10, QDate(2026, 1, 1));
        TransactionRecurrente r;
        r.libelle = "x"; r.compteId = a; r.type = Ops::Depense; r.montant = 1;
        r.frequence = Freq::Mensuelle; r.prochaineEcheance = QDate(2030, 1, 1);
        QVERIFY(db->ajouterRecurrence(r) > 0);

        QVERIFY2(db->reinitialiserDonnees(), qPrintable(db->derniereErreur()));
        QCOMPARE(db->listerComptes().size(), 0);
        QCOMPARE(db->dernieresTransactions(10).size(), 0);
        QCOMPARE(db->listerRecurrences().size(), 0);
        QCOMPARE(db->listerCategories().size(), 9);            // categories de base restaurees
        QCOMPARE(compte("Nouveau"), 1);                        // les ids repartent de 1
        QCOMPARE(db->patrimoineTotal(), qint64(0));
    }

    void persistanceSurDisque()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString chemin = dir.filePath("sous/dossier/test.db");   // dossiers crees automatiquement
        {
            DatabaseManager d;
            QVERIFY2(d.initialiserBase(chemin), qPrintable(d.derniereErreur()));
            Compte c; c.nom = "Persistant"; c.soldeInitial = 42;
            QVERIFY(d.ajouterCompte(c) > 0);
        }
        DatabaseManager d2;
        QVERIFY(d2.initialiserBase(chemin));
        QCOMPARE(d2.listerComptes().size(), 1);
        QCOMPARE(d2.listerComptes().first().soldeInitial, qint64(42));
        QCOMPARE(d2.listerCategories().size(), 9);             // pas de doublons au 2e demarrage
    }

    void fichierInvalide()
    {
        QTemporaryDir dir;
        const QString chemin = dir.filePath("faux.db");
        QFile f(chemin);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("ceci n'est pas une base de donnees SQLite, juste du texte.................");
        f.close();
        DatabaseManager d;
        QVERIFY(!d.initialiserBase(chemin));
        QVERIFY(!d.derniereErreur().isEmpty());
        QVERIFY(!d.estOuverte());
    }

    void sauvegardeEtRestauration()
    {
        QTemporaryDir dir;
        DatabaseManager d;
        QVERIFY(d.initialiserBase(dir.filePath("main.db")));
        Compte c; c.nom = "Avant";
        QVERIFY(d.ajouterCompte(c) > 0);
        const QString copie = dir.filePath("backup.db");
        QVERIFY2(d.sauvegarderVers(copie), qPrintable(d.derniereErreur()));

        QVERIFY(d.reinitialiserDonnees());
        QCOMPARE(d.listerComptes().size(), 0);
        QVERIFY2(d.restaurerDepuis(copie), qPrintable(d.derniereErreur()));
        QCOMPARE(d.listerComptes().size(), 1);
        QCOMPARE(d.listerComptes().first().nom, QString("Avant"));

        QFile faux(dir.filePath("faux.txt"));
        QVERIFY(faux.open(QIODevice::WriteOnly)); faux.write("pas sqlite"); faux.close();
        QVERIFY(!d.restaurerDepuis(dir.filePath("faux.txt")));
        QCOMPARE(d.listerComptes().size(), 1);                 // base intacte apres refus

        QVERIFY(!db->sauvegarderVers(dir.filePath("x.db")));   // base en memoire : refuse
    }

    // ------------------------------------------------------- demo + performance
    void donneesDemoEtPerformance()
    {
        QVERIFY2(db->chargerDonneesDemo(2026, 800), qPrintable(db->derniereErreur()));
        QCOMPARE(db->listerComptes().size(), 3);
        QCOMPARE(db->listerRecurrences().size(), 2);
        const int total = db->rechercherTransactions(0, 0, 0, 0, "", "").size();
        QVERIFY2(total > 9000, qPrintable(QString::number(total)));

        QElapsedTimer t;
        t.start();
        const QVector<BilanMensuel> b = db->bilanAnnuel(2026);
        const qint64 msBilan = t.restart();
        const int mars = db->rechercherTransactions(2026, 3, 0, 0, "", "").size();
        const qint64 msFiltre = t.restart();
        const int mot = db->rechercherTransactions(2026, 0, 0, 0, "", "marche").size();
        const qint64 msMotCle = t.elapsed();
        qInfo() << "transactions:" << total << "| bilan annuel:" << msBilan << "ms"
                << "| filtre mois:" << msFiltre << "ms (" << mars << "lignes)"
                << "| mot-cle sur l'annee:" << msMotCle << "ms (" << mot << "lignes)";
        QVERIFY(msBilan < 500);
        QVERIFY(msFiltre < 500);
        QVERIFY(msMotCle < 2000);

        // Mois de juillet : alimentation en depassement par construction.
        Categorie ali;
        for (const Categorie &c : db->listerCategories()) if (c.nom == "Alimentation") ali = c;
        QVERIFY(db->depensesCategorieMois(ali.id, 2026, 7) > ali.plafondMensuel);
        QCOMPARE(b.size(), 12);
    }
};

QTEST_GUILESS_MAIN(TstDatabaseManager)
#include "tst_databasemanager.moc"
