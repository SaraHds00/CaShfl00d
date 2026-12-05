#ifndef PAGES_H
#define PAGES_H

// ============================================================================
//  Les 6 pages du QStackedWidget. Chaque page :
//   - ne parle qu'au FinanceController (jamais a la base),
//   - se reconstruit entierement dans rafraichir(annee, mois),
//   - signale ses confirmations a la barre d'etat via message().
// ============================================================================

#include "pagebase.h"

class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QTableWidget;
class QVBoxLayout;

// ---- Page 1 : tableau de bord ----------------------------------------------
class PageTableauDeBord : public PageBase {
    Q_OBJECT
public:
    explicit PageTableauDeBord(FinanceController* c, QWidget* parent = nullptr);
    void rafraichir(int annee, int mois) override;
private:
    QLabel* m_kpiSolde;
    QLabel* m_kpiRevenus;
    QLabel* m_kpiDepenses;
    QLabel* m_kpiAlertes;
    QVBoxLayout* m_repartition;      // "Repartition des depenses par categorie"
    QVBoxLayout* m_budgets;          // "Etat des plafonds budgetaires"
    QTableWidget* m_dernieres;       // "5 dernieres operations"
};

// ---- Page 2 : transactions ---------------------------------------------------
class PageTransactions : public PageBase {
    Q_OBJECT
public:
    explicit PageTransactions(FinanceController* c, QWidget* parent = nullptr);
    void rafraichir(int annee, int mois) override;
private slots:
    void appliquerFiltres();
    void majEtatMois();
    void nouvelleTransaction();
private:
    void remplirListes();
    QLineEdit* m_recherche;
    QComboBox* m_compte;
    QComboBox* m_categorie;
    QComboBox* m_type;
    QComboBox* m_mois;
    QComboBox* m_annee;
    QTableWidget* m_table;
    QLabel* m_resume;
    bool m_initialisee = false;
    bool m_bloque = false;
    int m_periodeAnnee = 0;      // derniere periode globale vue : la page la suit quand elle change
    int m_periodeMois = 0;
};

// ---- Page 3 : comptes -----------------------------------------------------------
class PageComptes : public PageBase {
    Q_OBJECT
public:
    explicit PageComptes(FinanceController* c, QWidget* parent = nullptr);
    void rafraichir(int annee, int mois) override;
private slots:
    void nouveauCompte();
private:
    QGridLayout* m_grille;
    QLabel* m_vide;
};

// ---- Page 4 : budgets et categories --------------------------------------------
class PageBudgets : public PageBase {
    Q_OBJECT
public:
    explicit PageBudgets(FinanceController* c, QWidget* parent = nullptr);
    void rafraichir(int annee, int mois) override;
private slots:
    void nouvelleCategorie();
private:
    QVBoxLayout* m_liste;
    QLabel* m_sousTitre;
};

// ---- Page 5 : recurrences et echeances -----------------------------------------
class PageRecurrences : public PageBase {
    Q_OBJECT
public:
    explicit PageRecurrences(FinanceController* c, QWidget* parent = nullptr);
    void rafraichir(int annee, int mois) override;
private slots:
    void nouvelleRecurrence();
    void executerMaintenant();
private:
    QTableWidget* m_table;
};

// ---- Page 6 : donnees et outils -------------------------------------------------
class PageDonnees : public PageBase {
    Q_OBJECT
public:
    explicit PageDonnees(FinanceController* c, QWidget* parent = nullptr);
    void rafraichir(int annee, int mois) override;
public slots:
    void importer();                             // import CSV / JSON / XML (format deduit de l'extension)
    void exporterCsv();
    void exporterJson();
    void exporterXml();
signals:
    void themeDemande(bool sombre);              // la fenetre principale applique le theme
    void accentDemande(const QString& couleur);  // "" = couleur par defaut
private slots:
    void choisirAccent();
    void sauvegarder();
    void restaurer();
    void chargerDemo();
    void reinitialiser();
    void chargerPrototype();
private:
    void exporterVers(int format);               // format : ImportExportService::Format
    int m_annee;
};

#endif // PAGES_H
