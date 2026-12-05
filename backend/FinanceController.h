#ifndef FINANCECONTROLLER_H
#define FINANCECONTROLLER_H

// ============================================================================
//  FinanceController : logique metier (Pole 2) branchee sur la base (Pole 1).
//  - L'API publique reprend celle de la version "en memoire" : le frontend ne
//    change pas. Les montants restent des double ici ; ils sont convertis en
//    entiers (1 FCFA) a la frontiere avec la base (arrondi au franc).
//  - Le frontend n'appelle JAMAIS la base directement, uniquement ce controleur.
//  - donneesActualisees() est emis apres chaque modification reussie.
// ============================================================================

#include "Models.h"
#include "databasemanager.h"

#include <QDate>
#include <QList>
#include <QObject>
#include <QString>
#include <QVector>

class FinanceController : public QObject {
    Q_OBJECT
public:
    // cheminBase vide = emplacement standard ; ":memory:" = base temporaire (tests).
    explicit FinanceController(const QString& cheminBase = QString(), QObject* parent = nullptr);

    bool baseOuverte() const;
    QString derniereErreur() const;   // dernier message d'erreur de la base, pret a afficher

    // --- Gestion des comptes ---
    int ajouterCompte(const Compte& compte);          // id cree, -1 en cas d'echec
    bool modifierCompte(const Compte& compte);
    bool supprimerCompte(int compteId);               // supprime AUSSI ses transactions (CASCADE)
    int nombreTransactionsCompte(int compteId) const; // pour la confirmation de suppression
    bool deplacerCompte(int compteId, bool versLeHaut);
    QVector<Compte> getComptes() const;
    double calculerSoldeCompte(int compteId) const;
    double calculerSoldeTotal() const;

    // --- Gestion des categories et budgets ---
    int ajouterCategorie(const CategorieBudget& categorie);   // id cree, -1 en cas d'echec
    bool modifierCategorie(const CategorieBudget& categorie);
    bool supprimerCategorie(int categorieId);         // les transactions passent "sans categorie"
    QVector<CategorieBudget> getCategories() const;
    QVector<EtatBudget> calculerEtatsBudgetsMois(int annee, int mois) const;

    // --- Gestion des transactions ---
    bool ajouterTransaction(const Transaction& transaction, QString* messageErreur = nullptr);
    bool modifierTransaction(const Transaction& transaction, QString* messageErreur = nullptr);
    bool supprimerTransaction(int transactionId);
    QVector<Transaction> getTransactions() const;

    // --- Filtrage (-1 = "tous" pour compte et categorie ; categorieId 0 = "sans categorie") ---
    QVector<Transaction> filtrerTransactions(
        int compteId = -1,
        int categorieId = -1,
        bool filtrerType = false,
        TypeTransaction type = TypeTransaction::Depense,
        const QDate& dateDebut = QDate(),
        const QDate& dateFin = QDate(),
        const QString& texteRecherche = QString()
    ) const;

    // --- Calculs instantanes (revenus, depenses, economies / deficit) ---
    BilanPeriode calculerBilanMois(int annee, int mois) const;
    BilanPeriode calculerBilanAnnee(int annee) const;
    BilanPeriode calculerBilanGlobal() const;
    QVector<BilanPeriode> calculerBilanAnnuelParMois(int annee) const;   // 12 entrees (histogramme)

    // --- Bonus : transactions recurrentes et echeances ---
    bool ajouterTransactionRecurrente(const TransactionRecurrente& recurrence, QString* messageErreur = nullptr);
    bool modifierTransactionRecurrente(const TransactionRecurrente& recurrence, QString* messageErreur = nullptr);
    bool supprimerTransactionRecurrente(int recurrenceId);   // garde les transactions deja generees
    bool activerTransactionRecurrente(int recurrenceId, bool active);
    QVector<TransactionRecurrente> getTransactionsRecurrentes() const;
    int traiterEcheancesDues(const QDate& dateReference);   // nb de transactions creees, -1 si echec

    // --- Bonus : repartition par categorie (graphiques & rapports) ---
    QVector<RepartitionCategorie> calculerRepartitionDepenses(const QDate& dateDebut, const QDate& dateFin) const;

    // --- Donnees / outils ---
    bool reinitialiserDonnees();                      // remet aussi les categories par defaut
    bool sauvegarderBase(const QString& cheminDestination);
    bool restaurerBase(const QString& cheminSource);
    bool chargerDonneesDemo(int annee);

    // --- Import par lot : tout ou rien (transaction SQL englobante, utilisee par ImportExportService) ---
    bool commencerLot();
    bool validerLot();                                // false si une etape a echoue : la base a alors tout annule
    void annulerLot();

signals:
    void donneesActualisees();                        // a connecter au rafraichissement de l'UI
    void erreurSurvenue(const QString& message);

private:
    bool finir(bool succes);                          // emet le bon signal, renvoie succes

    Db::DatabaseManager m_db;
    bool m_pret = false;
};

#endif // FINANCECONTROLLER_H
