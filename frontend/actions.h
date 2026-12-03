#ifndef ACTIONS_H
#define ACTIONS_H

// ============================================================================
//  Actions de l'utilisateur partagees par la barre d'outils et les pages :
//  ouvrir la boite de dialogue, appeler le controleur, afficher l'erreur
//  eventuelle. Chaque fonction renvoie true si l'operation a reussi.
// ============================================================================

#include "Models.h"

class FinanceController;
class QWidget;

namespace Actions {

bool ajouterTransaction(FinanceController* c, QWidget* parent);
bool modifierTransaction(FinanceController* c, QWidget* parent, const Transaction& t);
bool supprimerTransaction(FinanceController* c, QWidget* parent, const Transaction& t);

bool ajouterCompte(FinanceController* c, QWidget* parent);
bool modifierCompte(FinanceController* c, QWidget* parent, const Compte& compte);
bool supprimerCompte(FinanceController* c, QWidget* parent, const Compte& compte);

bool ajouterCategorie(FinanceController* c, QWidget* parent);
bool modifierCategorie(FinanceController* c, QWidget* parent, const CategorieBudget& cat);
bool supprimerCategorie(FinanceController* c, QWidget* parent, const CategorieBudget& cat);

bool ajouterRecurrence(FinanceController* c, QWidget* parent);
bool modifierRecurrence(FinanceController* c, QWidget* parent, const TransactionRecurrente& r);
bool supprimerRecurrence(FinanceController* c, QWidget* parent, const TransactionRecurrente& r);

} // namespace Actions

#endif // ACTIONS_H
