#ifndef THEME_H
#define THEME_H

// ============================================================================
//  Theme clair / sombre + couleur d'accentuation, memorises avec QSettings.
//  La feuille de style est construite a partir d'une palette (clair ou sombre)
//  et de la couleur d'accent ; les couleurs "en ligne" (rouge, vert...) utilisees
//  par les pages viennent de Theme::vert(), Theme::rouge()... pour suivre le theme.
// ============================================================================

#include <QString>

namespace Theme {

struct Reglages {
    bool sombre = false;
    QString accent;                 // "#RRGGBB" ; vide = couleur par defaut
};

QString accentParDefaut();          // vert emeraude du prototype (#059669)
bool estSombre();                   // theme actuellement applique

// Feuille de style globale. Memorise aussi le theme courant (voir estSombre()).
QString feuilleDeStyle(bool sombre = false, const QString& accent = QString());

// Persistance (QSettings). Sans nom d'organisation (tests), ne lit ni n'ecrit rien.
Reglages charger();
void enregistrer(bool sombre, const QString& accent);

// Couleurs semantiques, adaptees au theme courant (#RRGGBB).
QString vert();
QString rouge();
QString orange();
QString bleu();
QString gris();
QString texteFort();
}

#endif // THEME_H
