#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

// ============================================================================
//  DatabaseManager : couche de persistance de Ca$hfl00d (Pole 1).
//
//  - Encapsule SQLite (driver QSQLITE) : aucun autre module n'ecrit de SQL.
//  - Toutes les requetes utilisent prepare() + bindValue() (anti-injection).
//  - Les operations multi-etapes sont atomiques (transaction SQL).
//  - Convention d'erreur : les methodes retournent false / -1 / liste vide en
//    cas d'echec ; le detail est dans derniereErreur() et le signal erreur().
//  - Montants : entiers (plus petite unite monetaire), voir models.h.
// ============================================================================

#include <QList>
#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QVector>

#include "dbmodels.h"

namespace Db {

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    // Instance partagee de l'application (acces pratique pour le backend).
    static DatabaseManager &instance();

    // Constructible aussi directement : utile pour les tests (base ":memory:").
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    // ---- Cycle de vie ------------------------------------------------------
    // Ouvre (et cree si besoin) la base. cheminFichier vide = emplacement
    // standard de l'application (AppDataLocation). ":memory:" = base temporaire.
    bool initialiserBase(const QString &cheminFichier = QString());
    bool estOuverte() const;
    QString cheminBase() const { return m_chemin; }
    QString derniereErreur() const { return m_derniereErreur; }
    void fermer();

    // ---- Comptes -----------------------------------------------------------
    int  ajouterCompte(const Compte &c);               // retourne l'id, -1 si echec
    bool modifierCompte(const Compte &c);
    bool supprimerCompte(int id);                      // CASCADE : supprime ses transactions
    int  nombreTransactionsCompte(int id) const;       // pour la confirmation de suppression
    bool mettreAJourOrdreComptes(const QList<int> &idsDansLOrdre);
    bool deplacerCompte(int id, bool versLeHaut);      // echange avec le voisin
    QList<Compte> listerComptes() const;               // tries par ordre_affichage
    bool chargerCompte(int id, Compte &out) const;
    qint64 soldeActuel(int compteId) const;            // soldeInitial + revenus - depenses
    qint64 patrimoineTotal() const;                    // somme des soldes actuels

    // ---- Categories / budgets ---------------------------------------------
    int  ajouterCategorie(const Categorie &c);
    bool modifierCategorie(const Categorie &c);
    bool supprimerCategorie(int id);                   // les transactions passent en "sans categorie"
    QList<Categorie> listerCategories() const;
    bool chargerCategorie(int id, Categorie &out) const;
    qint64 depensesCategorieMois(int categorieId, int annee, int mois) const;

    // ---- Transactions ------------------------------------------------------
    int  ajouterTransaction(const Transaction &t);
    bool modifierTransaction(const Transaction &t);
    bool supprimerTransaction(int id);
    bool chargerTransaction(int id, Transaction &out) const;
    QList<Transaction> rechercherTransactions(int annee, int mois, int compteId,
                                              int categorieId, const QString &typeOp,
                                              const QString &motCle) const;
    QList<Transaction> rechercherTransactions(const FiltreTransactions &f) const;
    QList<Transaction> dernieresTransactions(int n) const;

    // ---- Transactions recurrentes -----------------------------------------
    int  ajouterRecurrence(const TransactionRecurrente &r);
    bool modifierRecurrence(const TransactionRecurrente &r);
    bool supprimerRecurrence(int id);
    QList<TransactionRecurrente> listerRecurrences() const;
    // Genere les transactions reelles de toutes les echeances <= aujourdhui,
    // en rattrapant les periodes manquees (app fermee plusieurs mois), le tout
    // dans UNE transaction SQL. Retourne le nombre de transactions creees
    // (-1 en cas d'echec : rien n'est alors modifie).
    int  genererEcheancesDues(const QDate &aujourdhui);

    // ---- Agregats pour tableaux de bord et graphiques ---------------------
    QVector<BilanMensuel> bilanAnnuel(int annee) const;           // toujours 12 entrees
    QList<RepartitionCategorie> repartitionCategories(int annee, int mois,
                                                      const QString &typeOp = Ops::Depense) const; // mois=0 : annee entiere
    BilanMensuel totauxPeriode(int annee, int mois) const;        // mois=0 : annee entiere
    // Variantes par plage de dates (bornes incluses ; date invalide = pas de borne).
    BilanMensuel totauxPeriode(const QDate &debut, const QDate &fin) const;
    QList<RepartitionCategorie> repartitionCategories(const QDate &debut, const QDate &fin,
                                                      const QString &typeOp = Ops::Depense) const;

    // ---- Donnees / maintenance --------------------------------------------
    bool reinitialiserDonnees();                       // vide tout, remet les compteurs a zero
    bool sauvegarderVers(const QString &cheminDestination);
    bool restaurerDepuis(const QString &cheminSource);
    bool chargerDonneesDemo(int annee, int transactionsParMois = 25); // jeu realiste (demo / tests de perf)

    // ---- Transaction SQL "manuelle" (import en masse par le backend) ------
    // Imbriquable : seul l'appel le plus externe ouvre/valide reellement.
    bool commencerTransaction();
    bool validerTransaction();
    void annulerTransaction();

signals:
    void erreur(const QString &message);

private:
    bool creerSchema();
    bool insererCategoriesParDefaut();
    int  versionSchema() const;

    // Aides
    QSqlQuery requete() const;
    bool preparer(QSqlQuery &q, const QString &sql) const;
    bool executer(QSqlQuery &q) const;                 // exec + gestion d'erreur
    bool executerSimple(const QString &sql) const;
    void signalerErreur(const QString &contexte, const QString &detail) const;
    static QString normaliser(const QString &texte);   // minuscules + sans accents
    static QString traduireErreurSql(const QString &detail);
    bool recompacterOrdreComptes();
    int  idCategorieParNom(const QString &nom, const QString &couleur);
    static QString debutPeriode(int annee, int mois);
    static QString finPeriode(int annee, int mois);
    static Transaction transactionDepuis(const QSqlQuery &q);
    static TransactionRecurrente recurrenceDepuis(const QSqlQuery &q);

    QSqlDatabase     m_db;
    QString          m_nomConnexion;
    QString          m_chemin;
    mutable QString  m_derniereErreur;
    int              m_profondeurTx = 0;
    bool             m_txEchouee    = false;

    static constexpr int VERSION_SCHEMA = 1;
};

} // namespace Db

#endif // DATABASEMANAGER_H
