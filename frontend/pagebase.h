#ifndef PAGEBASE_H
#define PAGEBASE_H

#include "FinanceController.h"

#include <QWidget>

// Classe de base des 6 pages : acces au controleur (jamais a la base) et
// signal "message" pour la barre d'etat.
class PageBase : public QWidget {
    Q_OBJECT
public:
    explicit PageBase(FinanceController* controleur, QWidget* parent = nullptr)
        : QWidget(parent), m_ctrl(controleur) {}
    // Relit les donnees du controleur et reconstruit l'affichage.
    virtual void rafraichir(int annee, int mois) = 0;

signals:
    void message(const QString& texte);
    void naviguer(int indexPage);      // demande a la fenetre principale d'afficher une autre page

protected:
    FinanceController* m_ctrl;
};

#endif // PAGEBASE_H
