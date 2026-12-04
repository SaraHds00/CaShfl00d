#ifndef UI_HELPERS_H
#define UI_HELPERS_H

// Aides graphiques communes (cartes, couleurs de budget, nettoyage de layouts).

#include <QColor>
#include <QFrame>
#include <QLayout>
#include <QLayoutItem>
#include <QPushButton>
#include <QString>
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
    if (statut == QLatin1String("depasse")) return QStringLiteral("#dc2626");
    if (statut == QLatin1String("alerte"))  return QStringLiteral("#f59e0b");
    return QStringLiteral("#059669");
}

// Barre de progression arrondie, de couleur quelconque (#RRGGBB).
inline QString styleBarreCouleur(const QString& couleur)
{
    return QStringLiteral("QProgressBar{border:none;border-radius:4px;background:#e5e7eb;}"
                          "QProgressBar::chunk{border-radius:4px;background:%1;}").arg(couleur);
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
    return QStringLiteral("background: rgba(%1,%2,%3,40); color: %4; border-radius: 9px; padding: 1px 10px; font-size: 12px;")
        .arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.darker(140).name());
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
