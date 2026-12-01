#ifndef FINANCECONTROLLER_H
#define FINANCECONTROLLER_H

#include "Models.h"
#include <QDate>
#include <QString>
#include <QVector>

class FinanceController {
public:
    FinanceController() = default;

    // --- Gestion des comptes ---
    void ajouterCompte(const Compte& compte);
    bool modifierCompte(const Compte& compte);
    bool supprimerCompte(int compteId);
    QVector<Compte> getComptes() const;
    double calculerSoldeCompte(int compteId) const;
    double calculerSoldeTotal() const;

    // --- Gestion des categories et budgets ---
    void ajouterCategorie(const CategorieBudget& categorie);
    bool modifierCategorie(const CategorieBudget& categorie);
    bool supprimerCategorie(int categorieId);
    QVector<CategorieBudget> getCategories() const;
    QVector<EtatBudget> calculerEtatsBudgetsMois(int annee, int mois) const;

    // --- Gestion des transactions ---
    bool ajouterTransaction(const Transaction& transaction, QString* messageErreur = nullptr);
    bool modifierTransaction(const Transaction& transaction, QString* messageErreur = nullptr);
    bool supprimerTransaction(int transactionId);
    QVector<Transaction> getTransactions() const;

    // --- Filtrage ---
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

    // --- Bonus : transactions recurrentes et echeances ---
    bool ajouterTransactionRecurrente(const TransactionRecurrente& recurrence, QString* messageErreur = nullptr);
    bool activerTransactionRecurrente(int recurrenceId, bool active);
    QVector<TransactionRecurrente> getTransactionsRecurrentes() const;
    int traiterEcheancesDues(const QDate& dateReference);

    // --- Bonus : repartition par categorie (graphiques & rapports) ---
    QVector<RepartitionCategorie> calculerRepartitionDepenses(const QDate& dateDebut, const QDate& dateFin) const;

    // --- Reinitialisation securisee ---
    void reinitialiserDonnees();

private:
    int m_prochainIdCompte = 1;
    int m_prochainIdCategorie = 1;
    int m_prochainIdTransaction = 1;
    int m_prochainIdRecurrence = 1;

    QVector<Compte> m_comptes;
    QVector<CategorieBudget> m_categories;
    QVector<Transaction> m_transactions;
    QVector<TransactionRecurrente> m_recurrences;

    double calculerSoldeCompteInterne(int compteId) const;
    bool compteExiste(int compteId) const;
    bool categorieExiste(int categorieId) const;
    QString nomCategorieParId(int categorieId) const;
    static QDate dateEcheanceSuivante(const QDate& dateActuelle, FrequenceRecurrence frequence);
};


#endif // FINANCECONTROLLER_H
