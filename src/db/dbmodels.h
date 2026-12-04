#ifndef DB_MODELS_H
#define DB_MODELS_H

// ============================================================================
//  dbmodels.h : structures de donnees PARTAGEES entre les 3 poles.
//
//  Convention importante : tous les montants sont des entiers (qint64) exprimes
//  dans la plus petite unite de la monnaie (pour le franc CFA : 1 FCFA, car il
//  n'a pas de centimes). On evite ainsi les erreurs d'arrondi des flottants.
//  Le frontend convertit depuis/vers l'affichage (ex. QDoubleSpinBox).
// ============================================================================

#include <QDate>
#include <QMetaType>
#include <QString>
#include <QVector>

namespace Db {

namespace Ops {
const QString Revenu  = QStringLiteral("revenu");
const QString Depense = QStringLiteral("depense");
}

namespace Freq {
const QString Hebdomadaire = QStringLiteral("hebdomadaire");
const QString Mensuelle    = QStringLiteral("mensuelle");
const QString Annuelle     = QStringLiteral("annuelle");
}

struct Compte {
    int     id              = 0;
    QString nom;
    QString type;                 // "Mobile Money", "Epargne", "Portefeuille"...
    qint64  soldeInitial    = 0;
    int     ordreAffichage  = 0;
};

struct Categorie {
    int     id              = 0;
    QString nom;
    QString codeCouleur     = QStringLiteral("#888888");  // "#RRGGBB"
    qint64  plafondMensuel  = 0;     // 0 = pas de plafond
    bool    aUnPlafond() const { return plafondMensuel > 0; }
};

struct Transaction {
    int     id              = 0;
    int     compteId        = 0;
    int     categorieId     = 0;     // 0 = sans categorie
    QString type;                    // Ops::Revenu | Ops::Depense
    qint64  montant         = 0;     // toujours > 0, le signe est porte par "type"
    QDate   date;
    QString description;
    int     recurrenceId    = 0;     // 0 = saisie manuelle

    // Champs d'affichage remplis par les requetes de lecture (jointures).
    QString compteNom;
    QString categorieNom;
    QString categorieCouleur;

    bool estDepense() const { return type == Ops::Depense; }
    bool estRevenu()  const { return type == Ops::Revenu;  }
    bool estRecurrente() const { return recurrenceId > 0; }
};

struct TransactionRecurrente {
    int     id               = 0;
    QString libelle;
    int     compteId         = 0;
    int     categorieId      = 0;
    QString type;
    qint64  montant          = 0;
    QString frequence;               // Freq::*
    QDate   prochaineEcheance;
    bool    active           = true;
};

// Filtre de recherche : une valeur "neutre" = critere ignore.
struct FiltreTransactions {
    int     annee       = 0;         // 0 = toutes les annees
    int     mois        = 0;         // 0 = tous les mois (1..12 sinon)
    int     compteId    = 0;         // 0 = tous les comptes
    int     categorieId = 0;         // 0 = toutes ; -1 = "sans categorie" uniquement
    QString typeOp;                  // "" = tous
    QString motCle;                  // "" = aucun ; insensible a la casse ET aux accents
    QDate   dateDebut;               // invalide = pas de borne (incluse)
    QDate   dateFin;                 // invalide = pas de borne (incluse)
    int     limite      = 0;         // 0 = pas de limite
};

struct BilanMensuel {
    int    mois      = 0;            // 1..12
    qint64 revenus   = 0;
    qint64 depenses  = 0;
    qint64 epargneNette() const { return revenus - depenses; }
};

struct RepartitionCategorie {
    int     categorieId = 0;         // 0 = sans categorie
    QString nom;
    QString codeCouleur;
    qint64  total       = 0;
};

// Calcule la date suivante d'une echeance. QDate::addMonths gere les fins de
// mois (31 janvier + 1 mois = 28/29 fevrier). Retourne une date invalide si la
// frequence est inconnue.
inline QDate prochaineDate(const QDate &depuis, const QString &frequence)
{
    if (frequence == Freq::Hebdomadaire) return depuis.addDays(7);
    if (frequence == Freq::Mensuelle)    return depuis.addMonths(1);
    if (frequence == Freq::Annuelle)     return depuis.addYears(1);
    return QDate();
}

} // namespace Db

Q_DECLARE_METATYPE(Db::Compte)
Q_DECLARE_METATYPE(Db::Categorie)
Q_DECLARE_METATYPE(Db::Transaction)
Q_DECLARE_METATYPE(Db::TransactionRecurrente)

#endif // DB_MODELS_H
