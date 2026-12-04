#ifndef FORMAT_H
#define FORMAT_H

// Petites fonctions d'affichage partagees par toutes les pages.

#include "Models.h"

#include <QChar>
#include <QString>
#include <QtGlobal>

// 1234567 -> "1 234 567 FCFA" (espace fine insecable comme separateur de milliers)
inline QString formatMontant(double montant, bool avecUnite = true)
{
    qint64 v = qRound64(montant);
    const bool negatif = v < 0;
    if (negatif) v = -v;
    const QString chiffres = QString::number(v);
    QString out;
    int compteur = 0;
    for (int i = chiffres.size() - 1; i >= 0; --i) {
        out.prepend(chiffres.at(i));
        if (++compteur % 3 == 0 && i > 0) out.prepend(QChar(0x202F));
    }
    if (negatif) out.prepend(QLatin1Char('-'));
    if (avecUnite) out += QStringLiteral(" FCFA");
    return out;
}

inline QString nomMois(int mois)
{
    static const char *noms[] = { "Janvier", "F\xc3\xa9vrier", "Mars", "Avril", "Mai", "Juin", "Juillet",
                                  "Ao\xc3\xbbt", "Septembre", "Octobre", "Novembre", "D\xc3\xa9" "cembre" };
    return (mois >= 1 && mois <= 12) ? QString::fromUtf8(noms[mois - 1]) : QString();
}

// Libelle du type de compte (barre laterale, cartes de comptes).
inline QString nomTypeCompte(TypeCompte type)
{
    switch (type) {
    case TypeCompte::MtnMobileMoney: return QStringLiteral("Mobile Money");
    case TypeCompte::Epargne:        return QStringLiteral("\u00c9pargne");
    case TypeCompte::Portefeuille:   return QStringLiteral("Portefeuille");
    case TypeCompte::Banque:         return QStringLiteral("Banque");
    case TypeCompte::Autre:          return QStringLiteral("Autre");
    }
    return QString();
}

#endif // FORMAT_H
