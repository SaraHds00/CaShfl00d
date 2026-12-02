#ifndef BACKEND_MODELS_H
#define BACKEND_MODELS_H
#include <QDate>
#include <QString>

enum class TypeCompte {
    MtnMobileMoney,
    Epargne,
    Portefeuille,
    Banque,
    Autre
};

enum class TypeTransaction {
    Revenu,
    Depense
};

enum class FrequenceRecurrence {
    Hebdomadaire,
    Mensuelle,
    Annuelle
};

struct Compte {
    int id = 0;
    QString nom;
    TypeCompte type = TypeCompte::Portefeuille;
    double soldeInitial = 0.0;
    int ordreAffichage = 0;
};

struct CategorieBudget {
    int id = 0;
    QString nom;
    QString codeCouleur = "#2563eb";
    double plafondMensuel = 0.0;
};

struct Transaction {
    int id = 0;
    int compteId = 0;
    int categorieId = 0;
    TypeTransaction type = TypeTransaction::Depense;
    double montant = 0.0;
    QDate date;
    QString description;

    // Remplis en LECTURE seulement (jointures de la base) : utiles pour le tableau.
    int recurrenceId = 0;          // > 0 : generee par une recurrence
    QString compteNom;
    QString categorieNom;          // vide = sans categorie
    QString categorieCouleur;

    bool estValide() const {
        return compteId > 0 && montant > 0.0 && date.isValid();
    }
};

struct BilanPeriode {
    double totalRevenus = 0.0;
    double totalDepenses = 0.0;
    // Positif = economies / excedent ; negatif = deficit / perte
    double soldeNet = 0.0;
    double economies = 0.0;
    double deficit = 0.0;
};

struct EtatBudget {
    int categorieId = 0;
    QString nomCategorie;
    double plafondMensuel = 0.0;
    double depensesMois = 0.0;
    double tauxConsommation = 0.0;
    QString statut; // "normal", "alerte", "depasse"
};

struct TransactionRecurrente {
    int id = 0;
    QString libelle;
    int compteId = 0;
    int categorieId = 0;
    TypeTransaction type = TypeTransaction::Depense;
    double montant = 0.0;
    FrequenceRecurrence frequence = FrequenceRecurrence::Mensuelle;
    QDate prochaineEcheance;
    bool active = true;

    bool estValide() const {
        return !libelle.trimmed().isEmpty() && compteId > 0 && montant > 0.0 && prochaineEcheance.isValid();
    }
};

struct RepartitionCategorie {
    int categorieId = 0;
    QString nomCategorie;
    QString codeCouleur;
    double montantTotal = 0.0;
    double pourcentage = 0.0;
};

#endif // BACKEND_MODELS_H
