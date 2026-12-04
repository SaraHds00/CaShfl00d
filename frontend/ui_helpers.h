#ifndef UI_HELPERS_H
#define UI_HELPERS_H

// Aides graphiques communes (cartes, couleurs de budget, nettoyage de layouts).

#include "theme.h"

#include <QColor>
#include <QFrame>
#include <QLayout>
#include <QLayoutItem>
#include <QPushButton>
#include <QString>
#include <QStyle>
#include <QVariant>
#include <QWidget>

inline QFrame* creerCarte(QWidget* parent = nullptr)
{
    QFrame* f = new QFrame(parent);
    f->setObjectName(QStringLiteral("carte"));
    return f;
}

inline QPushButton* creerBouton(const QString& texte, const QString& nomObjet = QString(), QWidget* parent = nullptr)
{
    QPushButton* b = new QPushButton(texte, parent);
    if (!nomObjet.isEmpty()) b->setObjectName(nomObjet);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

// Vert (< 85 %), orange (85-100 %), rouge (> 100 %) : meme regle que la feuille de route.
inline QString couleurStatut(const QString& statut)
{
    if (statut == QLatin1String("depasse")) return Theme::rouge();
    if (statut == QLatin1String("alerte"))  return Theme::estSombre() ? QStringLiteral("#fbbf24") : QStringLiteral("#f59e0b");
    return Theme::vert();
}

// Barre de progression arrondie, de couleur quelconque (#RRGGBB).
inline QString styleBarreCouleur(const QString& couleur)
{
    // Le fond de la piste vient de la feuille de style globale (clair / sombre) : ici, seulement la couleur.
    return QStringLiteral("QProgressBar::chunk{border-radius:4px;background:%1;}").arg(couleur);
}

inline QString styleBarre(const QString& statut)
{
    return styleBarreCouleur(couleurStatut(statut));
}

// Style d'une "pastille" de categorie : fond pale de la couleur, texte plus fonce.
inline QString stylePastille(const QString& couleur)
{
    QColor c(couleur);
    if (!c.isValid()) c = QColor(QStringLiteral("#6b7280"));
    const bool sombre = Theme::estSombre();
    return QStringLiteral("background: rgba(%1,%2,%3,%5); color: %4; border-radius: 9px; padding: 1px 10px; font-size: 12px;")
        .arg(c.red()).arg(c.green()).arg(c.blue())
        .arg(sombre ? c.lighter(150).name() : c.darker(140).name())
        .arg(sombre ? 60 : 40);
}

// "Ton" d'un libelle (ok, negatif, revenu, depense, alerte, ou "" = couleur normale) :
// la couleur exacte vient de la feuille de style, donc elle suit le theme clair / sombre.
inline void definirTon(QWidget* w, const char* ton)
{
    w->setProperty("ton", QString::fromLatin1(ton));
    w->style()->unpolish(w);
    w->style()->polish(w);
}

// Supprime et detruit tout le contenu d'un layout (avant de le reconstruire).
inline void viderLayout(QLayout* layout)
{
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->hide();
            w->deleteLater();
        } else if (QLayout* sous = item->layout()) {
            viderLayout(sous);
        }
        delete item;
    }
}

#endif // UI_HELPERS_H
