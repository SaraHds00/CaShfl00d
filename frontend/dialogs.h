#ifndef DIALOGS_H
#define DIALOGS_H

// ============================================================================
//  Les 4 boites de dialogue de saisie (modales). Elles VALIDENT les champs
//  avant de se fermer ; elles n'appellent jamais le backend : c'est l'appelant
//  (voir actions.cpp) qui recupere l'objet saisi et le transmet au controleur.
// ============================================================================

#include "Models.h"

#include <QColor>
#include <QDialog>
#include <QVector>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLineEdit;
class QPushButton;

class DialogCompte : public QDialog {
    Q_OBJECT
public:
    explicit DialogCompte(QWidget* parent = nullptr);
    void setCompte(const Compte& c);
    Compte compte() const;
    void accept() override;
private:
    int m_id = 0;
    int m_ordre = 0;
    QLineEdit* m_nom;
    QComboBox* m_type;
    QDoubleSpinBox* m_solde;
};

class DialogCategorieBudget : public QDialog {
    Q_OBJECT
public:
    explicit DialogCategorieBudget(QWidget* parent = nullptr);
    void setCategorie(const CategorieBudget& c);
    CategorieBudget categorie() const;
    void accept() override;
private slots:
    void choisirCouleur();
private:
    void afficherCouleur();
    int m_id = 0;
    QColor m_couleur;
    QLineEdit* m_nom;
    QPushButton* m_boutonCouleur;
    QDoubleSpinBox* m_plafond;
};

class DialogTransaction : public QDialog {
    Q_OBJECT
public:
    DialogTransaction(const QVector<Compte>& comptes, const QVector<CategorieBudget>& categories,
                      QWidget* parent = nullptr);
    void setTransaction(const Transaction& t);
    Transaction transaction() const;
    void accept() override;
private:
    int m_id = 0;
    QComboBox* m_type;
    QComboBox* m_compte;
    QComboBox* m_categorie;
    QDoubleSpinBox* m_montant;
    QDateEdit* m_date;
    QLineEdit* m_description;
};

class DialogRecurrence : public QDialog {
    Q_OBJECT
public:
    DialogRecurrence(const QVector<Compte>& comptes, const QVector<CategorieBudget>& categories,
                     QWidget* parent = nullptr);
    void setRecurrence(const TransactionRecurrente& r);
    TransactionRecurrente recurrence() const;
    void accept() override;
private:
    int m_id = 0;
    bool m_active = true;
    QLineEdit* m_libelle;
    QComboBox* m_type;
    QComboBox* m_compte;
    QComboBox* m_categorie;
    QDoubleSpinBox* m_montant;
    QComboBox* m_frequence;
    QDateEdit* m_echeance;
};

#endif // DIALOGS_H
