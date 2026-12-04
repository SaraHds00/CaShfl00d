#include "actions.h"

#include "FinanceController.h"
#include "dialogs.h"
#include "format.h"

#include <QMessageBox>
#include <QPushButton>

namespace {

void echec(QWidget* parent, const QString& message)
{
    QMessageBox::warning(parent, QStringLiteral("Op\u00e9ration impossible"),
                         message.isEmpty() ? QStringLiteral("Une erreur est survenue.") : message);
}

bool confirmer(QWidget* parent, const QString& titre, const QString& texte)
{
    QMessageBox box(QMessageBox::Question, titre, texte, QMessageBox::NoButton, parent);
    QPushButton* oui = box.addButton(QStringLiteral("Supprimer"), QMessageBox::AcceptRole);
    QPushButton* non = box.addButton(QStringLiteral("Annuler"), QMessageBox::RejectRole);
    box.setDefaultButton(non);                               // par defaut : on ne supprime pas
    box.exec();
    return box.clickedButton() == static_cast<QAbstractButton*>(oui);
}

} // namespace

namespace Actions {

// ---- Transactions ----------------------------------------------------------
bool ajouterTransaction(FinanceController* c, QWidget* parent)
{
    DialogTransaction d(c->getComptes(), c->getCategories(), parent);
    if (d.exec() != QDialog::Accepted) return false;
    QString err;
    if (!c->ajouterTransaction(d.transaction(), &err)) { echec(parent, err); return false; }
    return true;
}

bool modifierTransaction(FinanceController* c, QWidget* parent, const Transaction& t)
{
    DialogTransaction d(c->getComptes(), c->getCategories(), parent);
    d.setTransaction(t);
    if (d.exec() != QDialog::Accepted) return false;
    QString err;
    if (!c->modifierTransaction(d.transaction(), &err)) { echec(parent, err); return false; }
    return true;
}

bool supprimerTransaction(FinanceController* c, QWidget* parent, const Transaction& t)
{
    const QString texte = QStringLiteral("Supprimer cette transaction ?\n\n%1 \u2014 %2")
                              .arg(t.date.toString(QStringLiteral("dd/MM/yyyy")), formatMontant(t.montant));
    if (!confirmer(parent, QStringLiteral("Supprimer la transaction"), texte)) return false;
    if (!c->supprimerTransaction(t.id)) { echec(parent, c->derniereErreur()); return false; }
    return true;
}

// ---- Comptes ---------------------------------------------------------------
bool ajouterCompte(FinanceController* c, QWidget* parent)
{
    DialogCompte d(parent);
    if (d.exec() != QDialog::Accepted) return false;
    if (c->ajouterCompte(d.compte()) < 0) { echec(parent, c->derniereErreur()); return false; }
    return true;
}

bool modifierCompte(FinanceController* c, QWidget* parent, const Compte& compte)
{
    DialogCompte d(parent);
    d.setCompte(compte);
    if (d.exec() != QDialog::Accepted) return false;
    if (!c->modifierCompte(d.compte())) { echec(parent, c->derniereErreur()); return false; }
    return true;
}

bool supprimerCompte(FinanceController* c, QWidget* parent, const Compte& compte)
{
    const int n = c->nombreTransactionsCompte(compte.id);
    QString texte = QStringLiteral("Supprimer le compte \u00ab %1 \u00bb ?").arg(compte.nom);
    if (n > 0) {
        texte += QStringLiteral("\n\nAttention : ses %1 transaction(s) seront \u00e9galement supprim\u00e9es.").arg(n);
    }
    if (!confirmer(parent, QStringLiteral("Supprimer le compte"), texte)) return false;
    if (!c->supprimerCompte(compte.id)) { echec(parent, c->derniereErreur()); return false; }
    return true;
}

// ---- Categories / budgets ----------------------------------------------------
bool ajouterCategorie(FinanceController* c, QWidget* parent)
{
    DialogCategorieBudget d(parent);
    if (d.exec() != QDialog::Accepted) return false;
    if (c->ajouterCategorie(d.categorie()) < 0) { echec(parent, c->derniereErreur()); return false; }
    return true;
}

bool modifierCategorie(FinanceController* c, QWidget* parent, const CategorieBudget& cat)
{
    DialogCategorieBudget d(parent);
    d.setCategorie(cat);
    if (d.exec() != QDialog::Accepted) return false;
    if (!c->modifierCategorie(d.categorie())) { echec(parent, c->derniereErreur()); return false; }
    return true;
}

bool supprimerCategorie(FinanceController* c, QWidget* parent, const CategorieBudget& cat)
{
    const QString texte = QStringLiteral("Supprimer la cat\u00e9gorie \u00ab %1 \u00bb ?\n\n"
                                         "Ses transactions sont conserv\u00e9es (elles passent \u00ab sans cat\u00e9gorie \u00bb).")
                              .arg(cat.nom);
    if (!confirmer(parent, QStringLiteral("Supprimer la cat\u00e9gorie"), texte)) return false;
    if (!c->supprimerCategorie(cat.id)) { echec(parent, c->derniereErreur()); return false; }
    return true;
}

// ---- Recurrences ---------------------------------------------------------------
bool ajouterRecurrence(FinanceController* c, QWidget* parent)
{
    DialogRecurrence d(c->getComptes(), c->getCategories(), parent);
    if (d.exec() != QDialog::Accepted) return false;
    QString err;
    if (!c->ajouterTransactionRecurrente(d.recurrence(), &err)) { echec(parent, err); return false; }
    return true;
}

bool modifierRecurrence(FinanceController* c, QWidget* parent, const TransactionRecurrente& r)
{
    DialogRecurrence d(c->getComptes(), c->getCategories(), parent);
    d.setRecurrence(r);
    if (d.exec() != QDialog::Accepted) return false;
    QString err;
    if (!c->modifierTransactionRecurrente(d.recurrence(), &err)) { echec(parent, err); return false; }
    return true;
}

bool supprimerRecurrence(FinanceController* c, QWidget* parent, const TransactionRecurrente& r)
{
    const QString texte = QStringLiteral("Supprimer la r\u00e9currence \u00ab %1 \u00bb ?\n\n"
                                         "Les transactions d\u00e9j\u00e0 g\u00e9n\u00e9r\u00e9es sont conserv\u00e9es.").arg(r.libelle);
    if (!confirmer(parent, QStringLiteral("Supprimer la r\u00e9currence"), texte)) return false;
    if (!c->supprimerTransactionRecurrente(r.id)) { echec(parent, c->derniereErreur()); return false; }
    return true;
}

} // namespace Actions
