#include <QSignalSpy>
#include <QtTest>

#include "FinanceController.h"

class TstFinanceController : public QObject
{
    Q_OBJECT
    FinanceController *fc = nullptr;

    int compte(const QString &nom, double solde = 0.0, TypeCompte t = TypeCompte::Portefeuille)
    {
        Compte c; c.nom = nom; c.type = t; c.soldeInitial = solde;
        return fc->ajouterCompte(c);
    }
    int categorie(const QString &nom, double plafond = 0.0)
    {
        CategorieBudget c; c.nom = nom; c.plafondMensuel = plafond;
        return fc->ajouterCategorie(c);
    }
    bool tx(int compteId, int catId, TypeTransaction type, double montant, const QDate &d,
            const QString &desc = QString(), QString *err = nullptr)
    {
        Transaction t; t.compteId = compteId; t.categorieId = catId; t.type = type;
        t.montant = montant; t.date = d; t.description = desc;
        return fc->ajouterTransaction(t, err);
    }

private slots:
    void init()    { fc = new FinanceController(":memory:"); QVERIFY(fc->baseOuverte()); }
    void cleanup() { delete fc; fc = nullptr; }

    void comptesEtSoldes()
    {
        const int a = compte("MoMo", 10000, TypeCompte::MtnMobileMoney);
        const int b = compte("Epargne", 500, TypeCompte::Epargne);
        QVERIFY(a > 0 && b > 0);
        QVERIFY(tx(a, 0, TypeTransaction::Revenu, 2000, QDate(2026, 1, 5)));
        QVERIFY(tx(a, 0, TypeTransaction::Depense, 300, QDate(2026, 1, 6)));
        QCOMPARE(fc->calculerSoldeCompte(a), 11700.0);
        QCOMPARE(fc->calculerSoldeTotal(), 12200.0);
        const QVector<Compte> l = fc->getComptes();
        QCOMPARE(l.size(), 2);
        QVERIFY(l[0].type == TypeCompte::MtnMobileMoney);      // aller-retour du type enum <-> texte
        QVERIFY(l[1].type == TypeCompte::Epargne);
        QVERIFY(fc->deplacerCompte(b, true));
        QCOMPARE(fc->getComptes()[0].nom, QString("Epargne"));
        QCOMPARE(fc->nombreTransactionsCompte(a), 2);
        QVERIFY(fc->supprimerCompte(a));
        QCOMPARE(fc->getTransactions().size(), 0);             // CASCADE
    }

    void erreursRemonteesAuFrontend()
    {
        QString err;
        QVERIFY(!tx(9999, 0, TypeTransaction::Depense, 50, QDate(2026, 1, 1), "x", &err));
        QVERIFY2(!err.isEmpty(), "message d'erreur attendu pour un compte inexistant");
        err.clear();
        const int a = compte("A");
        QVERIFY(!tx(a, 0, TypeTransaction::Depense, -5, QDate(2026, 1, 1), "x", &err));
        QVERIFY(!err.isEmpty());
        QVERIFY(!tx(a, 4242, TypeTransaction::Depense, 5, QDate(2026, 1, 1), "x", &err));   // categorie inconnue
        QVERIFY(err.contains("inexistant") || err.contains("Reference"));
        QCOMPARE(compte("A"), -1);                              // doublon de nom
        QVERIFY(!fc->derniereErreur().isEmpty());
    }

    void signalDonneesActualisees()
    {
        QSignalSpy ok(fc, &FinanceController::donneesActualisees);
        QSignalSpy ko(fc, &FinanceController::erreurSurvenue);
        const int a = compte("A");
        QCOMPARE(ok.count(), 1);
        QVERIFY(tx(a, 0, TypeTransaction::Depense, 10, QDate(2026, 1, 1)));
        QCOMPARE(ok.count(), 2);
        QVERIFY(!fc->supprimerTransaction(9999));               // echec : pas de rafraichissement
        QCOMPARE(ok.count(), 2);
        QCOMPARE(ko.count(), 1);
    }

    void etatsDesBudgets()
    {
        const int a = compte("A");
        const int c1 = categorie("Nourriture", 10000);
        const int c2 = categorie("Sorties", 10000);          // noms hors categories par defaut
        const int c3 = categorie("Deplacements", 10000);
        QVERIFY(c1 > 0 && c2 > 0 && c3 > 0);
        QVERIFY(tx(a, c1, TypeTransaction::Depense, 8500,  QDate(2026, 3, 5)));    // 85 % : alerte
        QVERIFY(tx(a, c2, TypeTransaction::Depense, 10001, QDate(2026, 3, 6)));    // > 100 % : depasse
        QVERIFY(tx(a, c3, TypeTransaction::Depense, 5000,  QDate(2026, 3, 7)));    // normal
        QVERIFY(tx(a, c3, TypeTransaction::Depense, 99999, QDate(2026, 4, 7)));    // autre mois : ignore
        QMap<QString, EtatBudget> m;
        for (const EtatBudget &e : fc->calculerEtatsBudgetsMois(2026, 3)) m.insert(e.nomCategorie, e);
        QCOMPARE(m["Nourriture"].statut, QString("alerte"));
        QCOMPARE(m["Sorties"].statut, QString("depasse"));
        QCOMPARE(m["Deplacements"].statut, QString("normal"));
        QCOMPARE(m["Deplacements"].depensesMois, 5000.0);
        QVERIFY(qAbs(m["Nourriture"].tauxConsommation - 85.0) < 1e-9);
    }

    void filtrageEquivalentALaVersionMemoire()
    {
        const int a = compte("Momo"), b = compte("Cash");
        const int ali = categorie("Nourriture");
        QVERIFY(tx(a, ali, TypeTransaction::Depense, 1500, QDate(2026, 3, 10), "\u00c9picerie du coin"));
        QVERIFY(tx(a, 0,   TypeTransaction::Depense, 800,  QDate(2026, 3, 20), "Taxi"));
        QVERIFY(tx(b, ali, TypeTransaction::Revenu,  9000, QDate(2026, 4, 2),  "Cadeau"));

        QCOMPARE(fc->filtrerTransactions().size(), 3);                                 // tout : -1, -1
        QCOMPARE(fc->filtrerTransactions(a).size(), 2);
        QCOMPARE(fc->filtrerTransactions(-1, ali).size(), 2);
        QCOMPARE(fc->filtrerTransactions(-1, 0).size(), 1);                            // 0 = sans categorie
        QCOMPARE(fc->filtrerTransactions(-1, -1, true, TypeTransaction::Revenu).size(), 1);
        QCOMPARE(fc->filtrerTransactions(-1, -1, false, TypeTransaction::Depense,
                                         QDate(2026, 3, 15), QDate(2026, 3, 31)).size(), 1);
        QCOMPARE(fc->filtrerTransactions(-1, -1, false, TypeTransaction::Depense,
                                         QDate(), QDate(), "epicerie").size(), 1);     // sans accent ni casse
        const Transaction t = fc->filtrerTransactions(-1, ali, true, TypeTransaction::Depense).first();
        QCOMPARE(t.compteNom, QString("Momo"));
        QCOMPARE(t.categorieNom, QString("Nourriture"));
    }

    void bilansEtRepartition()
    {
        const int a = compte("A");
        const int ali = categorie("Nourriture"), tr = categorie("Voyage");
        QVERIFY(tx(a, 0,   TypeTransaction::Revenu,  10000, QDate(2026, 1, 5)));
        QVERIFY(tx(a, ali, TypeTransaction::Depense, 3000,  QDate(2026, 1, 6)));
        QVERIFY(tx(a, tr,  TypeTransaction::Depense, 1000,  QDate(2026, 1, 7)));
        QVERIFY(tx(a, ali, TypeTransaction::Depense, 20000, QDate(2026, 2, 7)));

        const BilanPeriode jan = fc->calculerBilanMois(2026, 1);
        QCOMPARE(jan.totalRevenus, 10000.0);
        QCOMPARE(jan.totalDepenses, 4000.0);
        QCOMPARE(jan.economies, 6000.0);
        QCOMPARE(jan.deficit, 0.0);
        const BilanPeriode fev = fc->calculerBilanMois(2026, 2);
        QCOMPARE(fev.deficit, 20000.0);                                               // perte
        QCOMPARE(fc->calculerBilanAnnee(2026).totalDepenses, 24000.0);
        QCOMPARE(fc->calculerBilanGlobal().totalRevenus, 10000.0);
        const QVector<BilanPeriode> mois = fc->calculerBilanAnnuelParMois(2026);
        QCOMPARE(mois.size(), 12);
        QCOMPARE(mois[0].totalDepenses, 4000.0);
        QCOMPARE(mois[5].totalDepenses, 0.0);

        const QVector<RepartitionCategorie> rep = fc->calculerRepartitionDepenses(QDate(2026, 1, 1), QDate(2026, 1, 31));
        QCOMPARE(rep.size(), 2);
        QCOMPARE(rep[0].nomCategorie, QString("Nourriture"));
        QVERIFY(qAbs(rep[0].pourcentage - 75.0) < 1e-9);
        QVERIFY(qAbs(rep[1].pourcentage - 25.0) < 1e-9);
    }

    void recurrences()
    {
        const int a = compte("A");
        TransactionRecurrente r;
        r.libelle = "Loyer"; r.compteId = a; r.type = TypeTransaction::Depense; r.montant = 80000;
        r.frequence = FrequenceRecurrence::Mensuelle; r.prochaineEcheance = QDate(2026, 1, 31);
        QString err;
        QVERIFY(fc->ajouterTransactionRecurrente(r, &err));
        QSignalSpy spy(fc, &FinanceController::donneesActualisees);
        QCOMPARE(fc->traiterEcheancesDues(QDate(2026, 4, 15)), 3);                    // rattrapage de 3 mois
        QCOMPARE(spy.count(), 1);
        QCOMPARE(fc->traiterEcheancesDues(QDate(2026, 4, 15)), 0);                    // idempotent
        QCOMPARE(fc->getTransactions().size(), 3);
        QVERIFY(fc->getTransactions().first().recurrenceId > 0);
        const int id = fc->getTransactionsRecurrentes().first().id;
        QVERIFY(fc->activerTransactionRecurrente(id, false));
        QVERIFY(!fc->getTransactionsRecurrentes().first().active);
        QCOMPARE(fc->traiterEcheancesDues(QDate(2027, 1, 1)), 0);
        TransactionRecurrente m = fc->getTransactionsRecurrentes().first();
        m.montant = 90000;
        QVERIFY(fc->modifierTransactionRecurrente(m, &err));
        QCOMPARE(fc->getTransactionsRecurrentes().first().montant, 90000.0);
        QVERIFY(fc->supprimerTransactionRecurrente(id));
        QCOMPARE(fc->getTransactionsRecurrentes().size(), 0);
        QCOMPARE(fc->getTransactions().size(), 3);                                    // historique conserve
        r.montant = -1;
        QVERIFY(!fc->ajouterTransactionRecurrente(r, &err));
        QVERIFY(!err.isEmpty());
    }

    void reinitialisation()
    {
        const int a = compte("A", 100);
        QVERIFY(tx(a, 0, TypeTransaction::Depense, 10, QDate(2026, 1, 1)));
        QVERIFY(fc->reinitialiserDonnees());
        QCOMPARE(fc->getComptes().size(), 0);
        QCOMPARE(fc->getTransactions().size(), 0);
        QVERIFY(fc->getCategories().size() > 0);                                       // categories de base
        QCOMPARE(compte("Nouveau"), 1);
    }

    void donneesDemo()
    {
        QVERIFY(fc->chargerDonneesDemo(2026));
        QVERIFY(fc->getComptes().size() == 3);
        QVERIFY(fc->getTransactions().size() > 200);
        QCOMPARE(fc->calculerBilanAnnuelParMois(2026).size(), 12);
    }
};

QTEST_GUILESS_MAIN(TstFinanceController)
#include "tst_financecontroller.moc"
