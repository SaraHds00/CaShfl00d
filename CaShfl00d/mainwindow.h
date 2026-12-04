#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// ============================================================================
//  Fenetre principale (Pole 3) : barre laterale fixe (240 px) + QStackedWidget
//  de 6 pages, barre d'outils (actions rapides + periode globale) et barre
//  d'etat. Ne contient AUCUN SQL : tout passe par le FinanceController.
// ============================================================================

#include "FinanceController.h"

#include <QMainWindow>

class PageBase;
class QAction;
class QComboBox;
class QPushButton;
class QLabel;
class QListWidget;
class QStackedWidget;
class QTimer;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    // cheminBase vide = emplacement standard ; ":memory:" pour les tests.
    explicit MainWindow(const QString& cheminBase = QString(), QWidget* parent = nullptr);

    FinanceController* controleur() { return &m_ctrl; }

public slots:
    void afficherPage(int index);               // slot : connecte au signal naviguer() des pages
    void definirTheme(bool sombre);              // theme clair / sombre (memorise)
    void definirAccent(const QString& couleur);  // couleur d'accentuation ("" = defaut, memorisee)

private slots:
    void rafraichirTout();                       // connecte a donneesActualisees() et aux selecteurs de periode
    void nouvelleTransaction();
    void nouveauCompte();
    void nouvelleCategorie();
    void afficherMessage(const QString& texte);
    void afficherErreur(const QString& texte);
    void majMenuActif(int ligne);                // surligne l'entree de menu choisie (fond vert)
    void restaurerEtat();                        // remet le message Pret dans la barre d etat
    void basculerTheme();
    void choisirAccent();
    void afficherManuel();
    void afficherAPropos();

private:
    QWidget* creerBarreLaterale();
    void creerBarreOutils();
    void creerMenus();
    void creerBarreEtat();
    void appliquerTheme(bool avecMessage);
    int annee() const;
    int mois() const;

    FinanceController m_ctrl;                    // declare en premier : la base s'ouvre avant les widgets
    QListWidget* m_menu = nullptr;
    QListWidget* m_listeComptes = nullptr;
    QLabel* m_patrimoine = nullptr;
    QStackedWidget* m_pages = nullptr;
    QLabel* m_etat = nullptr;                    // message de la barre d etat (a gauche)
    QTimer* m_minuterie = nullptr;
    QComboBox* m_comboAnnee = nullptr;
    QComboBox* m_comboMois = nullptr;
    QList<PageBase*> m_listePages;
    bool m_sombre = false;
    QString m_accent;                            // "" = couleur par defaut
    QPushButton* m_boutonTheme = nullptr;
    QAction* m_actionClair = nullptr;
    QAction* m_actionSombre = nullptr;
};

#endif // MAINWINDOW_H
