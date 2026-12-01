#include "FinanceController.h"

bool FinanceController::compteExiste(int compteId) const {
    for (const Compte& c : m_comptes) {
        if (c.id == compteId) {
            return true;
        }
    }
    return false;
}

bool FinanceController::categorieExiste(int categorieId) const {
    for (const CategorieBudget& cat : m_categories) {
        if (cat.id == categorieId) {
            return true;
        }
    }
    return false;
}

QString FinanceController::nomCategorieParId(int categorieId) const {
    for (const CategorieBudget& cat : m_categories) {
        if (cat.id == categorieId) {
            return cat.nom;
        }
    }
    return QStringLiteral("Sans categorie");
}

double FinanceController::calculerSoldeCompteInterne(int compteId) const {
    double solde = 0.0;
    for (const Compte& c : m_comptes) {
        if (c.id == compteId) {
            solde = c.soldeInitial;
            break;
        }
    }

    for (const Transaction& t : m_transactions) {
        if (t.compteId == compteId) {
            if (t.type == TypeTransaction::Revenu) {
                solde += t.montant;
            } else {
                solde -= t.montant;
            }
        }
    }
    return solde;
}

void FinanceController::ajouterCompte(const Compte& compte) {
    Compte nouveau = compte;
    nouveau.id = m_prochainIdCompte++;
    m_comptes.append(nouveau);
}

bool FinanceController::modifierCompte(const Compte& compte) {
    for (Compte& c : m_comptes) {
        if (c.id == compte.id) {
            c.nom = compte.nom;
            c.type = compte.type;
            c.soldeInitial = compte.soldeInitial;
            c.ordreAffichage = compte.ordreAffichage;
            return true;
        }
    }
    return false;
}

bool FinanceController::supprimerCompte(int compteId) {
    for (int i = 0; i < m_comptes.size(); ++i) {
        if (m_comptes[i].id == compteId) {
            m_comptes.remove(i);
            return true;
        }
    }
    return false;
}

QVector<Compte> FinanceController::getComptes() const {
    return m_comptes;
}

double FinanceController::calculerSoldeCompte(int compteId) const {
    return calculerSoldeCompteInterne(compteId);
}

double FinanceController::calculerSoldeTotal() const {
    double total = 0.0;
    for (const Compte& c : m_comptes) {
        total += calculerSoldeCompteInterne(c.id);
    }
    return total;
}

void FinanceController::ajouterCategorie(const CategorieBudget& categorie) {
    CategorieBudget nouvelle = categorie;
    nouvelle.id = m_prochainIdCategorie++;
    m_categories.append(nouvelle);
}

bool FinanceController::modifierCategorie(const CategorieBudget& categorie) {
    for (CategorieBudget& cat : m_categories) {
        if (cat.id == categorie.id) {
            cat.nom = categorie.nom;
            cat.codeCouleur = categorie.codeCouleur;
            cat.plafondMensuel = categorie.plafondMensuel;
            return true;
        }
    }
    return false;
}

bool FinanceController::supprimerCategorie(int categorieId) {
    for (int i = 0; i < m_categories.size(); ++i) {
        if (m_categories[i].id == categorieId) {
            m_categories.remove(i);
            return true;
        }
    }
    return false;
}

QVector<CategorieBudget> FinanceController::getCategories() const {
    return m_categories;
}

QVector<EtatBudget> FinanceController::calculerEtatsBudgetsMois(int annee, int mois) const {
    QVector<EtatBudget> etats;
    etats.reserve(m_categories.size());

    for (const CategorieBudget& cat : m_categories) {
        double depensesMois = 0.0;
        for (const Transaction& t : m_transactions) {
            if (t.type == TypeTransaction::Depense &&
                t.categorieId == cat.id &&
                t.date.isValid() &&
                t.date.year() == annee &&
                t.date.month() == mois) {
                depensesMois += t.montant;
            }
        }

        EtatBudget etat;
        etat.categorieId = cat.id;
        etat.nomCategorie = cat.nom;
        etat.plafondMensuel = cat.plafondMensuel;
        etat.depensesMois = depensesMois;

        if (cat.plafondMensuel > 0.0) {
            etat.tauxConsommation = (depensesMois / cat.plafondMensuel) * 100.0;
            if (etat.tauxConsommation > 100.0) {
                etat.statut = QStringLiteral("depasse");
            } else if (etat.tauxConsommation >= 80.0) {
                etat.statut = QStringLiteral("alerte");
            } else {
                etat.statut = QStringLiteral("normal");
            }
        } else {
            etat.tauxConsommation = 0.0;
            etat.statut = QStringLiteral("normal");
        }

        etats.append(etat);
    }

    return etats;
}

bool FinanceController::ajouterTransaction(const Transaction& transaction, QString* messageErreur) {
    if (!transaction.estValide()) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("Transaction invalide : verifiez le compte, le montant et la date.");
        }
        return false;
    }

    if (!compteExiste(transaction.compteId)) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("Le compte selectionne n'existe pas.");
        }
        return false;
    }

    Transaction nouvelle = transaction;
    nouvelle.id = m_prochainIdTransaction++;
    m_transactions.append(nouvelle);
    return true;
}

bool FinanceController::modifierTransaction(const Transaction& transaction, QString* messageErreur) {
    if (!transaction.estValide()) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("Transaction invalide : verifiez le compte, le montant et la date.");
        }
        return false;
    }

    if (!compteExiste(transaction.compteId)) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("Le compte selectionne n'existe pas.");
        }
        return false;
    }

    for (Transaction& t : m_transactions) {
        if (t.id == transaction.id) {
            t.compteId = transaction.compteId;
            t.categorieId = transaction.categorieId;
            t.type = transaction.type;
            t.montant = transaction.montant;
            t.date = transaction.date;
            t.description = transaction.description;
            return true;
        }
    }

    if (messageErreur) {
        *messageErreur = QStringLiteral("Transaction introuvable.");
    }
    return false;
}

bool FinanceController::supprimerTransaction(int transactionId) {
    for (int i = 0; i < m_transactions.size(); ++i) {
        if (m_transactions[i].id == transactionId) {
            m_transactions.remove(i);
            return true;
        }
    }
    return false;
}

QVector<Transaction> FinanceController::getTransactions() const {
    return m_transactions;
}

QVector<Transaction> FinanceController::filtrerTransactions(
    int compteId,
    int categorieId,
    bool filtrerType,
    TypeTransaction type,
    const QDate& dateDebut,
    const QDate& dateFin,
    const QString& texteRecherche) const {
    QVector<Transaction> resultats;
    const QString motif = texteRecherche.trimmed();

    for (const Transaction& t : m_transactions) {
        if (compteId >= 0 && t.compteId != compteId) {
            continue;
        }
        if (categorieId >= 0 && t.categorieId != categorieId) {
            continue;
        }
        if (filtrerType && t.type != type) {
            continue;
        }
        if (dateDebut.isValid() && (!t.date.isValid() || t.date < dateDebut)) {
            continue;
        }
        if (dateFin.isValid() && (!t.date.isValid() || t.date > dateFin)) {
            continue;
        }
        if (!motif.isEmpty() && !t.description.contains(motif, Qt::CaseInsensitive)) {
            continue;
        }

        resultats.append(t);
    }

    return resultats;
}

BilanPeriode FinanceController::calculerBilanMois(int annee, int mois) const {
    BilanPeriode bilan;
    for (const Transaction& t : m_transactions) {
        if (t.date.isValid() && t.date.year() == annee && t.date.month() == mois) {
            if (t.type == TypeTransaction::Revenu) {
                bilan.totalRevenus += t.montant;
            } else {
                bilan.totalDepenses += t.montant;
            }
        }
    }

    bilan.soldeNet = bilan.totalRevenus - bilan.totalDepenses;
    if (bilan.soldeNet > 0.0) {
        bilan.economies = bilan.soldeNet;
    } else if (bilan.soldeNet < 0.0) {
        bilan.deficit = -bilan.soldeNet;
    }
    return bilan;
}

BilanPeriode FinanceController::calculerBilanAnnee(int annee) const {
    BilanPeriode bilan;
    for (const Transaction& t : m_transactions) {
        if (t.date.isValid() && t.date.year() == annee) {
            if (t.type == TypeTransaction::Revenu) {
                bilan.totalRevenus += t.montant;
            } else {
                bilan.totalDepenses += t.montant;
            }
        }
    }

    bilan.soldeNet = bilan.totalRevenus - bilan.totalDepenses;
    if (bilan.soldeNet > 0.0) {
        bilan.economies = bilan.soldeNet;
    } else if (bilan.soldeNet < 0.0) {
        bilan.deficit = -bilan.soldeNet;
    }
    return bilan;
}

BilanPeriode FinanceController::calculerBilanGlobal() const {
    BilanPeriode bilan;
    for (const Transaction& t : m_transactions) {
        if (t.type == TypeTransaction::Revenu) {
            bilan.totalRevenus += t.montant;
        } else {
            bilan.totalDepenses += t.montant;
        }
    }

    bilan.soldeNet = bilan.totalRevenus - bilan.totalDepenses;
    if (bilan.soldeNet > 0.0) {
        bilan.economies = bilan.soldeNet;
    } else if (bilan.soldeNet < 0.0) {
        bilan.deficit = -bilan.soldeNet;
    }
    return bilan;
}

QDate FinanceController::dateEcheanceSuivante(const QDate& dateActuelle, FrequenceRecurrence frequence) {
    if (!dateActuelle.isValid()) {
        return QDate();
    }

    switch (frequence) {
    case FrequenceRecurrence::Quotidienne:
        return dateActuelle.addDays(1);
    case FrequenceRecurrence::Hebdomadaire:
        return dateActuelle.addDays(7);
    case FrequenceRecurrence::Mensuelle:
        return dateActuelle.addMonths(1);
    case FrequenceRecurrence::Annuelle:
        return dateActuelle.addYears(1);
    }

    return dateActuelle.addMonths(1);
}

bool FinanceController::ajouterTransactionRecurrente(const TransactionRecurrente& recurrence, QString* messageErreur) {
    if (recurrence.montant <= 0.0) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("Le montant de la recurrence doit etre strictement positif.");
        }
        return false;
    }

    if (!recurrence.prochaineEcheance.isValid()) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("La date de prochaine echeance est invalide.");
        }
        return false;
    }

    if (!compteExiste(recurrence.compteId)) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("Le compte associe a la recurrence n'existe pas.");
        }
        return false;
    }

    TransactionRecurrente nouvelle = recurrence;
    nouvelle.id = m_prochainIdRecurrence++;
    m_recurrences.append(nouvelle);
    return true;
}

bool FinanceController::activerTransactionRecurrente(int recurrenceId, bool active) {
    for (TransactionRecurrente& rec : m_recurrences) {
        if (rec.id == recurrenceId) {
            rec.active = active;
            return true;
        }
    }
    return false;
}

QVector<TransactionRecurrente> FinanceController::getTransactionsRecurrentes() const {
    return m_recurrences;
}

int FinanceController::traiterEcheancesDues(const QDate& dateReference) {
    if (!dateReference.isValid()) {
        return 0;
    }

    int nombreGenerees = 0;

    for (TransactionRecurrente& rec : m_recurrences) {
        if (!rec.active || !rec.prochaineEcheance.isValid() || !compteExiste(rec.compteId)) {
            continue;
        }

        while (rec.prochaineEcheance <= dateReference) {
            Transaction t;
            t.id = m_prochainIdTransaction++;
            t.compteId = rec.compteId;
            t.categorieId = rec.categorieId;
            t.type = rec.type;
            t.montant = rec.montant;
            t.date = rec.prochaineEcheance;
            t.description = QStringLiteral("Transaction recurrente #%1").arg(rec.id);
            m_transactions.append(t);
            ++nombreGenerees;

            rec.prochaineEcheance = dateEcheanceSuivante(rec.prochaineEcheance, rec.frequence);
        }
    }

    return nombreGenerees;
}

QVector<RepartitionCategorie> FinanceController::calculerRepartitionDepenses(const QDate& dateDebut, const QDate& dateFin) const {
    QVector<RepartitionCategorie> repartitions;
    double totalDepensesPeriode = 0.0;

    for (const Transaction& t : m_transactions) {
        if (t.type != TypeTransaction::Depense || !t.date.isValid()) {
            continue;
        }
        if (dateDebut.isValid() && t.date < dateDebut) {
            continue;
        }
        if (dateFin.isValid() && t.date > dateFin) {
            continue;
        }

        totalDepensesPeriode += t.montant;

        int indexTrouve = -1;
        for (int i = 0; i < repartitions.size(); ++i) {
            if (repartitions[i].categorieId == t.categorieId) {
                indexTrouve = i;
                break;
            }
        }

        if (indexTrouve >= 0) {
            repartitions[indexTrouve].montantTotal += t.montant;
        } else {
            RepartitionCategorie rep;
            rep.categorieId = t.categorieId;
            rep.nomCategorie = nomCategorieParId(t.categorieId);
            rep.montantTotal = t.montant;
            rep.pourcentage = 0.0;
            repartitions.append(rep);
        }
    }

    if (totalDepensesPeriode > 0.0) {
        for (RepartitionCategorie& rep : repartitions) {
            rep.pourcentage = (rep.montantTotal / totalDepensesPeriode) * 100.0;
        }
    }

    return repartitions;
}

void FinanceController::reinitialiserDonnees() {
    m_comptes.clear();
    m_categories.clear();
    m_transactions.clear();
    m_recurrences.clear();

    m_prochainIdCompte = 1;
    m_prochainIdCategorie = 1;
    m_prochainIdTransaction = 1;
    m_prochainIdRecurrence = 1;
}
