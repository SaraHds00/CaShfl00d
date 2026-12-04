#ifndef DEMOPROTOTYPE_H
#define DEMOPROTOTYPE_H

// ============================================================================
//  Jeu de donnees "prototype" : reproduit exactement l'ecran du prototype retenu
//  (3 comptes, 4 budgets, 5 operations en novembre 2026, patrimoine 198 000 FCFA).
//  Passe uniquement par le FinanceController (aucun SQL).
// ============================================================================

#include "FinanceController.h"

#include <QDate>
#include <QString>

namespace DemoPrototype {

// Annee et mois des operations d'exemple (a selectionner dans la barre d'outils).
inline int annee() { return 2026; }
inline int mois()  { return 11; }

// Retrouve une categorie par son nom (sinon la cree) et fixe couleur et plafond.
inline int categorie(FinanceController* c, const QString& nom, const QString& couleur, double plafond)
{
    CategorieBudget cat;
    bool trouvee = false;
    const QVector<CategorieBudget> existantes = c->getCategories();
    for (const CategorieBudget& e : existantes) {
        if (e.nom.compare(nom, Qt::CaseInsensitive) == 0) { cat = e; trouvee = true; break; }
    }
    cat.nom = nom;
    cat.codeCouleur = couleur;
    cat.plafondMensuel = plafond;
    if (trouvee) return c->modifierCategorie(cat) ? cat.id : -1;
    return c->ajouterCategorie(cat);
}

// Remplit une base VIDE de comptes. Renvoie false en cas d'echec (voir c->derniereErreur()).
inline bool charger(FinanceController* c)
{
    auto compte = [&](const QString& nom, TypeCompte type, double solde) {
        Compte k;
        k.nom = nom; k.type = type; k.soldeInitial = solde;
        return c->ajouterCompte(k);
    };
    const int mtn  = compte(QStringLiteral("MTN Mobile Money"),    TypeCompte::MtnMobileMoney, 45000);
    const int port = compte(QStringLiteral("Portefeuille Esp\u00e8ces"), TypeCompte::Portefeuille, 18500);
    const int epar = compte(QStringLiteral("Compte \u00c9pargne"), TypeCompte::Epargne, 120000);
    if (mtn < 0 || port < 0 || epar < 0) return false;

    const int alim  = categorie(c, QStringLiteral("Alimentation"),        QStringLiteral("#10B981"), 40000);
    const int trans = categorie(c, QStringLiteral("Transport & Zem"),     QStringLiteral("#3B82F6"), 20000);
    const int inter = categorie(c, QStringLiteral("Internet & T\u00e9l\u00e9com"), QStringLiteral("#8B5CF6"), 15000);
    const int loisi = categorie(c, QStringLiteral("Loisirs & Sorties"),   QStringLiteral("#F59E0B"), 15000);
    const int revus = categorie(c, QStringLiteral("Revenus / Bourse"),    QStringLiteral("#16A34A"), 0);
    if (alim < 0 || trans < 0 || inter < 0 || loisi < 0 || revus < 0) return false;

    auto op = [&](int compteId, int catId, TypeTransaction type, double montant, int jour, const QString& desc) {
        Transaction t;
        t.compteId = compteId; t.categorieId = catId; t.type = type; t.montant = montant;
        t.date = QDate(annee(), mois(), jour); t.description = desc;
        return c->ajouterTransaction(t);
    };
    return op(mtn,  revus, TypeTransaction::Revenu,  75000,  2, QStringLiteral("Allocation mensuelle #bourse"))
        && op(mtn,  inter, TypeTransaction::Depense, 10000,  5, QStringLiteral("Forfait Internet 4G #etudes"))
        && op(port, alim,  TypeTransaction::Depense, 24500, 10, QStringLiteral("Courses supermarch\u00e9 #alimentation"))
        && op(port, trans, TypeTransaction::Depense, 12000, 14, QStringLiteral("D\u00e9placements campus Calavi #transport"))
        && op(mtn,  loisi, TypeTransaction::Depense, 14000, 20, QStringLiteral("Sortie cin\u00e9ma & restaurant #weekend"));
}

} // namespace DemoPrototype

#endif // DEMOPROTOTYPE_H
