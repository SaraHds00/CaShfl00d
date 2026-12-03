#ifndef UI_HELPERS_H
#define UI_HELPERS_H

// Aides graphiques communes (cartes, couleurs de budget, nettoyage de layouts).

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
    if (statut == QLatin1String("depasse")) return QStringLiteral("#e74c3c");
    if (statut == QLatin1String("alerte"))  return QStringLiteral("#f39c12");
    return QStringLiteral("#2ecc71");
}

inline QString styleBarre(const QString& statut)
{
    return QStringLiteral("QProgressBar{border:none;border-radius:5px;background:#e5e7eb;height:10px;}"
                          "QProgressBar::chunk{border-radius:5px;background:%1;}").arg(couleurStatut(statut));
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
