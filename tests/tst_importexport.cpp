// Tests de ImportExportService : CSV, JSON, XML (aller-retour, tout-ou-rien, doublons, securite).
#include "ImportExportService.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

typedef ImportExportService::Format Format;

class TstImportExport : public QObject {
    Q_OBJECT

private:
    // Petite base de depart : 2 comptes, 2 categories, 3 transactions (dont une description "difficile").
    static void remplir(FinanceController& c)
    {
        Compte mtn; mtn.nom = "MTN Mobile Money"; mtn.type = TypeCompte::MtnMobileMoney; mtn.soldeInitial = 45000;
        Compte esp; esp.nom = "Portefeuille Esp\u00e8ces"; esp.type = TypeCompte::Portefeuille; esp.soldeInitial = 18500;
        const int idMtn = c.ajouterCompte(mtn);
        const int idEsp = c.ajouterCompte(esp);
        CategorieBudget a; a.nom = "Alimentation"; a.codeCouleur = "#10B981"; a.plafondMensuel = 40000;
        CategorieBudget l; l.nom = "Loisirs & Sorties"; l.codeCouleur = "#F59E0B"; l.plafondMensuel = 15000;
        const int idA = c.ajouterCategorie(a);
        const int idL = c.ajouterCategorie(l);
        auto op = [&](int compte, int cat, TypeTransaction type, double m, int jour, const QString& d) {
            Transaction t; t.compteId = compte; t.categorieId = cat; t.type = type; t.montant = m;
            t.date = QDate(2026, 11, jour); t.description = d;
            QVERIFY(c.ajouterTransaction(t));
        };
        op(idMtn, 0, TypeTransaction::Revenu, 75000, 2, "Allocation ; mensuelle \"bourse\"");
        op(idEsp, idA, TypeTransaction::Depense, 24500, 10, "Courses supermarch\u00e9 #alimentation");
        op(idMtn, idL, TypeTransaction::Depense, 14000, 20, "Sortie cin\u00e9ma\net restaurant");
    }

private slots:
    void allerRetourPourChaqueFormat_data()
    {
        QTest::addColumn<int>("format");
        QTest::newRow("csv") << static_cast<int>(Format::Csv);
        QTest::newRow("json") << static_cast<int>(Format::Json);
        QTest::newRow("xml") << static_cast<int>(Format::Xml);
    }

    void allerRetourPourChaqueFormat()
    {
        QFETCH(int, format);
        const Format f = static_cast<Format>(format);
        FinanceController source(":memory:");
        remplir(source);
        const QByteArray octets = ImportExportService(&source).exporterVersOctets(f);

        FinanceController cible(":memory:");
        cible.reinitialiserDonnees();
        ImportExportService service(&cible);
        const ImportExportService::ResultatImport r = service.importerDepuisOctets(octets, f);
        QVERIFY2(r.succes, qPrintable(r.message + r.erreurs.join(" | ")));
        QCOMPARE(r.transactionsImportees, 3);
        QCOMPARE(r.comptesCrees, 2);

        QCOMPARE(cible.getTransactions().size(), 3);
        QCOMPARE(cible.calculerBilanMois(2026, 11).totalRevenus, 75000.0);
        QCOMPARE(cible.calculerBilanMois(2026, 11).totalDepenses, 38500.0);
        // Les textes "difficiles" (point-virgule, guillemets, retour a la ligne) survivent a l'aller-retour.
        bool trouvee = false;
        const QVector<Transaction> tx = cible.getTransactions();
        for (int i = 0; i < tx.size(); ++i)
            if (tx.at(i).description.startsWith("Allocation ; mensuelle \"bourse\"")) trouvee = true;
        QVERIFY(trouvee);
        if (f != Format::Csv) {                                  // JSON et XML rapportent aussi soldes et plafonds
            double solde = 0;
            const QVector<Compte> comptes = cible.getComptes();
            for (int i = 0; i < comptes.size(); ++i)
                if (comptes.at(i).nom == "MTN Mobile Money") solde = comptes.at(i).soldeInitial;
            QCOMPARE(solde, 45000.0);
        }
    }

    void csvAccepteFormatsFrancaisEtEntetesSouples()
    {
        FinanceController c(":memory:");
        c.reinitialiserDonnees();
        ImportExportService s(&c);
        const QByteArray csv = "\xEF\xBB\xBF" "montant;DATE;Type;Compte;Cat\xC3\xA9gorie\r\n"
                               "\"14 000,50\";20/11/2026;D\xC3\xA9pense;Caisse;Transport\r\n"
                               "75000 FCFA;2026-11-02;revenu;Caisse;\r\n";
        const ImportExportService::ResultatImport r = s.importerDepuisOctets(csv, Format::Csv);
        QVERIFY2(r.succes, qPrintable(r.message + r.erreurs.join(" | ")));
        QCOMPARE(r.transactionsImportees, 2);
        QCOMPARE(c.calculerBilanMois(2026, 11).totalDepenses, 14001.0);      // 14000,50 arrondi au franc
        QCOMPARE(c.calculerBilanMois(2026, 11).totalRevenus, 75000.0);
    }

    void toutOuRien_uneLigneInvalideAnnuleTout()
    {
        FinanceController c(":memory:");
        c.reinitialiserDonnees();
        ImportExportService s(&c);
        const QByteArray csv = "Date;Compte;Categorie;Type;Montant;Description\n"
                               "2026-11-02;Caisse;;Revenu;75000;ok\n"
                               "2026-11-03;Caisse;;Depense;abc;montant invalide\n"
                               "2026-13-40;Caisse;;Depense;100;date invalide\n"
                               "2026-11-05;Caisse;;Virement;100;type invalide\n";
        const ImportExportService::ResultatImport r = s.importerDepuisOctets(csv, Format::Csv);
        QVERIFY(!r.succes);
        QCOMPARE(r.erreursTotal, 3);
        QVERIFY(r.erreurs.first().startsWith("Ligne 3"));            // numero de ligne du fichier
        QCOMPARE(c.getTransactions().size(), 0);                     // rien n'a ete importe
        QCOMPARE(c.getComptes().size(), 0);                          // pas meme le compte "Caisse"
    }

    void lotAnnuleLaisseLaBaseIntacte()
    {
        FinanceController c(":memory:");
        c.reinitialiserDonnees();
        QVERIFY(c.commencerLot());
        Compte k; k.nom = "Temporaire"; k.soldeInitial = 10;
        QVERIFY(c.ajouterCompte(k) > 0);
        c.annulerLot();
        QCOMPARE(c.getComptes().size(), 0);                          // la transaction SQL a bien tout annule
        QVERIFY(c.commencerLot());
        QVERIFY(c.ajouterCompte(k) > 0);
        QVERIFY(c.validerLot());
        QCOMPARE(c.getComptes().size(), 1);
    }

    void doublonsIgnores_etUnSeulRafraichissement()
    {
        FinanceController source(":memory:");
        remplir(source);
        const QByteArray octets = ImportExportService(&source).exporterVersOctets(Format::Csv);

        ImportExportService s(&source);                              // on reimporte dans la base d'origine
        QSignalSpy spy(&source, SIGNAL(donneesActualisees()));
        const ImportExportService::ResultatImport r = s.importerDepuisOctets(octets, Format::Csv);
        QVERIFY(r.succes);
        QCOMPARE(r.transactionsImportees, 0);
        QCOMPARE(r.doublonsIgnores, 3);
        QCOMPARE(source.getTransactions().size(), 3);                // rien n'a ete double

        FinanceController vide(":memory:");
        vide.reinitialiserDonnees();
        QSignalSpy spy2(&vide, SIGNAL(donneesActualisees()));
        QVERIFY(ImportExportService(&vide).importerDepuisOctets(octets, Format::Csv).succes);
        QCOMPARE(spy2.count(), 1);                                   // un seul rafraichissement pour 3 lignes
    }

    void injectionDeFormulesNeutraliseeEtRestituee()
    {
        FinanceController c(":memory:");
        c.reinitialiserDonnees();
        Compte k; k.nom = "=CMD()"; k.soldeInitial = 0;
        const int id = c.ajouterCompte(k);
        Transaction t; t.compteId = id; t.type = TypeTransaction::Depense; t.montant = 500;
        t.date = QDate(2026, 11, 5); t.description = "@SUM(A1:A9)";
        QVERIFY(c.ajouterTransaction(t));
        const QByteArray csv = ImportExportService(&c).exporterVersOctets(Format::Csv);
        QVERIFY(csv.contains(";'@SUM(A1:A9)"));                      // apostrophe devant @ : Excel n'execute pas
        QVERIFY(csv.contains("'=CMD()"));

        FinanceController autre(":memory:");
        autre.reinitialiserDonnees();
        QVERIFY(ImportExportService(&autre).importerDepuisOctets(csv, Format::Csv).succes);
        QCOMPARE(autre.getTransactions().first().description, QString("@SUM(A1:A9)"));   // texte d'origine restitue
        QCOMPARE(autre.getComptes().first().nom, QString("=CMD()"));
    }

    void xmlAvecDtdRefuse()
    {
        FinanceController c(":memory:");
        c.reinitialiserDonnees();
        const QByteArray xml = "<?xml version=\"1.0\"?>\n<!DOCTYPE cashfl00d [<!ENTITY x \"boum\">]>\n"
                               "<cashfl00d><transactions/></cashfl00d>";
        const ImportExportService::ResultatImport r = ImportExportService(&c).importerDepuisOctets(xml, Format::Xml);
        QVERIFY(!r.succes);
        QVERIFY(r.erreurs.first().contains("DTD"));
    }

    void jsonSimpleTableauAccepte()
    {
        FinanceController c(":memory:");
        c.reinitialiserDonnees();
        const QByteArray json = "[{\"date\":\"2026-11-02\",\"compte\":\"Caisse\",\"type\":\"Revenu\",\"montant\":\"1 500\"},"
                                "{\"date\":\"2026-11-03\",\"compte\":\"Caisse\",\"type\":\"Depense\",\"montant\":250,\"categorie\":\"Cantine\"}]";
        const ImportExportService::ResultatImport r = ImportExportService(&c).importerDepuisOctets(json, Format::Json);
        QVERIFY2(r.succes, qPrintable(r.message + r.erreurs.join(" | ")));
        QCOMPARE(r.transactionsImportees, 2);
        QCOMPARE(r.categoriesCreees, 1);
    }

    void fichiersInvalidesRefuses()
    {
        FinanceController c(":memory:");
        c.reinitialiserDonnees();
        ImportExportService s(&c);
        QVERIFY(!s.importerDepuisOctets("", Format::Csv).succes);
        QVERIFY(!s.importerDepuisOctets("Date;Montant\n2026-11-02;5", Format::Csv).succes);        // colonnes manquantes
        QVERIFY(!s.importerDepuisOctets("{pas du json", Format::Json).succes);
        QVERIFY(!s.importerDepuisOctets("<autre/>", Format::Xml).succes);
        QVERIFY(!s.importerDepuisOctets("Date;Compte;Categorie;Type;Montant;Description\n\"2026-11-02;x", Format::Csv).succes);
        QCOMPARE(c.getTransactions().size(), 0);
    }

    void exportEtImportVersDesFichiers()
    {
        QTemporaryDir dossier;
        QVERIFY(dossier.isValid());
        FinanceController source(":memory:");
        remplir(source);
        ImportExportService s(&source);
        const QString chemin = dossier.path() + "/export.json";
        QString erreur;
        QVERIFY2(s.exporter(chemin, Format::Json, &erreur), qPrintable(erreur));

        Format format;
        QVERIFY(ImportExportService::formatDepuisChemin(chemin, &format));
        QCOMPARE(static_cast<int>(format), static_cast<int>(Format::Json));
        QVERIFY(!ImportExportService::formatDepuisChemin("note.txt", &format));

        FinanceController cible(":memory:");
        cible.reinitialiserDonnees();
        const ImportExportService::ResultatImport r = ImportExportService(&cible).importer(chemin, format);
        QVERIFY2(r.succes, qPrintable(r.message));
        QCOMPARE(cible.getTransactions().size(), 3);
        QVERIFY(!ImportExportService(&cible).importer(dossier.path() + "/absent.csv", Format::Csv).succes);
        QVERIFY(!s.exporter(dossier.path() + "/inexistant/x.csv", Format::Csv, &erreur));
    }
};

QTEST_MAIN(TstImportExport)
#include "tst_importexport.moc"
