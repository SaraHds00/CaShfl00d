#include "dialogs.h"

#include <QColorDialog>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

// Champ "montant" : entier en FCFA, separateur de milliers.
QDoubleSpinBox* creerChampMontant(QWidget* parent)
{
    QDoubleSpinBox* s = new QDoubleSpinBox(parent);
    s->setDecimals(0);
    s->setRange(0, 1000000000000.0);
    s->setSingleStep(1000);
    s->setSuffix(QStringLiteral(" FCFA"));
    s->setGroupSeparatorShown(true);
    return s;
}

QComboBox* creerComboType(QWidget* parent)
{
    QComboBox* c = new QComboBox(parent);
    c->addItem(QStringLiteral("D\u00e9pense"), static_cast<int>(TypeTransaction::Depense));
    c->addItem(QStringLiteral("Revenu"), static_cast<int>(TypeTransaction::Revenu));
    return c;
}

QComboBox* creerComboComptes(const QVector<Compte>& comptes, QWidget* parent)
{
    QComboBox* c = new QComboBox(parent);
    for (const Compte& cpt : comptes) c->addItem(cpt.nom, cpt.id);
    return c;
}

QComboBox* creerComboCategories(const QVector<CategorieBudget>& categories, QWidget* parent)
{
    QComboBox* c = new QComboBox(parent);
    c->addItem(QStringLiteral("(Sans cat\u00e9gorie)"), 0);
    for (const CategorieBudget& cat : categories) c->addItem(cat.nom, cat.id);
    return c;
}

void selectionnerParDonnee(QComboBox* c, int valeur)
{
    const int i = c->findData(valeur);
    if (i >= 0) c->setCurrentIndex(i);
}

// Empile le formulaire et les boutons OK / Annuler.
void assembler(QDialog* d, QFormLayout* form)
{
    QDialogButtonBox* boutons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, d);
    boutons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Enregistrer"));
    boutons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Annuler"));
    QObject::connect(boutons, SIGNAL(accepted()), d, SLOT(accept()));
    QObject::connect(boutons, SIGNAL(rejected()), d, SLOT(reject()));
    QVBoxLayout* principal = new QVBoxLayout(d);
    principal->addLayout(form);
    principal->addWidget(boutons);
    d->setMinimumWidth(380);
}

void avertir(QWidget* parent, const QString& message)
{
    QMessageBox::warning(parent, QStringLiteral("Champ invalide"), message);
}

} // namespace

// ============================================================================
//  DialogCompte
// ============================================================================
DialogCompte::DialogCompte(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Compte"));
    m_nom = new QLineEdit(this);
    m_nom->setPlaceholderText(QStringLiteral("ex. MTN Mobile Money"));
    m_type = new QComboBox(this);
    m_type->addItem(QStringLiteral("Mobile Money"), static_cast<int>(TypeCompte::MtnMobileMoney));
    m_type->addItem(QStringLiteral("\u00c9pargne"), static_cast<int>(TypeCompte::Epargne));
    m_type->addItem(QStringLiteral("Portefeuille"), static_cast<int>(TypeCompte::Portefeuille));
    m_type->addItem(QStringLiteral("Banque"), static_cast<int>(TypeCompte::Banque));
    m_type->addItem(QStringLiteral("Autre"), static_cast<int>(TypeCompte::Autre));
    m_solde = creerChampMontant(this);

    QFormLayout* form = new QFormLayout;
    form->addRow(QStringLiteral("Nom"), m_nom);
    form->addRow(QStringLiteral("Type"), m_type);
    form->addRow(QStringLiteral("Solde initial"), m_solde);
    assembler(this, form);
}

void DialogCompte::setCompte(const Compte& c)
{
    m_id = c.id;
    m_ordre = c.ordreAffichage;
    m_nom->setText(c.nom);
    selectionnerParDonnee(m_type, static_cast<int>(c.type));
    m_solde->setValue(c.soldeInitial);
    setWindowTitle(QStringLiteral("Modifier le compte"));
}

Compte DialogCompte::compte() const
{
    Compte c;
    c.id = m_id;
    c.ordreAffichage = m_ordre;
    c.nom = m_nom->text().trimmed();
    c.type = static_cast<TypeCompte>(m_type->currentData().toInt());
    c.soldeInitial = m_solde->value();
    return c;
}

void DialogCompte::accept()
{
    if (m_nom->text().trimmed().isEmpty()) {
        avertir(this, QStringLiteral("Le nom du compte est obligatoire."));
        return;
    }
    QDialog::accept();
}

// ============================================================================
//  DialogCategorieBudget
// ============================================================================
DialogCategorieBudget::DialogCategorieBudget(QWidget* parent) : QDialog(parent), m_couleur(QStringLiteral("#3498DB"))
{
    setWindowTitle(QStringLiteral("Cat\u00e9gorie et budget"));
    m_nom = new QLineEdit(this);
    m_nom->setPlaceholderText(QStringLiteral("ex. Alimentation"));
    m_boutonCouleur = new QPushButton(this);
    connect(m_boutonCouleur, SIGNAL(clicked()), this, SLOT(choisirCouleur()));
    m_plafond = creerChampMontant(this);
    m_plafond->setSpecialValueText(QStringLiteral("Aucun plafond"));

    QFormLayout* form = new QFormLayout;
    form->addRow(QStringLiteral("Nom"), m_nom);
    form->addRow(QStringLiteral("Couleur"), m_boutonCouleur);
    form->addRow(QStringLiteral("Plafond mensuel"), m_plafond);
    assembler(this, form);
    afficherCouleur();
}

void DialogCategorieBudget::afficherCouleur()
{
    m_boutonCouleur->setText(m_couleur.name().toUpper());
    m_boutonCouleur->setStyleSheet(QStringLiteral("background:%1; color:%2; padding:6px; border-radius:4px;")
                                       .arg(m_couleur.name(),
                                            m_couleur.lightness() > 140 ? QStringLiteral("#111") : QStringLiteral("#fff")));
}

void DialogCategorieBudget::choisirCouleur()
{
    const QColor c = QColorDialog::getColor(m_couleur, this, QStringLiteral("Couleur de la cat\u00e9gorie"));
    if (c.isValid()) {
        m_couleur = c;
        afficherCouleur();
    }
}

void DialogCategorieBudget::setCategorie(const CategorieBudget& c)
{
    m_id = c.id;
    m_nom->setText(c.nom);
    if (QColor(c.codeCouleur).isValid()) m_couleur = QColor(c.codeCouleur);
    m_plafond->setValue(c.plafondMensuel);
    afficherCouleur();
    setWindowTitle(QStringLiteral("Modifier la cat\u00e9gorie"));
}

CategorieBudget DialogCategorieBudget::categorie() const
{
    CategorieBudget c;
    c.id = m_id;
    c.nom = m_nom->text().trimmed();
    c.codeCouleur = m_couleur.name().toUpper();
    c.plafondMensuel = m_plafond->value();
    return c;
}

void DialogCategorieBudget::accept()
{
    if (m_nom->text().trimmed().isEmpty()) {
        avertir(this, QStringLiteral("Le nom de la cat\u00e9gorie est obligatoire."));
        return;
    }
    QDialog::accept();
}

// ============================================================================
//  DialogTransaction
// ============================================================================
DialogTransaction::DialogTransaction(const QVector<Compte>& comptes, const QVector<CategorieBudget>& categories,
                                     QWidget* parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Transaction"));
    m_type = creerComboType(this);
    m_compte = creerComboComptes(comptes, this);
    m_categorie = creerComboCategories(categories, this);
    m_montant = creerChampMontant(this);
    m_date = new QDateEdit(QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_description = new QLineEdit(this);
    m_description->setPlaceholderText(QStringLiteral("(facultatif)"));

    QFormLayout* form = new QFormLayout;
    form->addRow(QStringLiteral("Type"), m_type);
    form->addRow(QStringLiteral("Montant"), m_montant);
    form->addRow(QStringLiteral("Compte"), m_compte);
    form->addRow(QStringLiteral("Cat\u00e9gorie"), m_categorie);
    form->addRow(QStringLiteral("Date"), m_date);
    form->addRow(QStringLiteral("Description"), m_description);
    assembler(this, form);
}

void DialogTransaction::setTransaction(const Transaction& t)
{
    m_id = t.id;
    selectionnerParDonnee(m_type, static_cast<int>(t.type));
    selectionnerParDonnee(m_compte, t.compteId);
    selectionnerParDonnee(m_categorie, t.categorieId);
    m_montant->setValue(t.montant);
    m_date->setDate(t.date);
    m_description->setText(t.description);
    setWindowTitle(QStringLiteral("Modifier la transaction"));
}

Transaction DialogTransaction::transaction() const
{
    Transaction t;
    t.id = m_id;
    t.type = static_cast<TypeTransaction>(m_type->currentData().toInt());
    t.compteId = m_compte->currentData().toInt();
    t.categorieId = m_categorie->currentData().toInt();
    t.montant = m_montant->value();
    t.date = m_date->date();
    t.description = m_description->text().trimmed();
    return t;
}

void DialogTransaction::accept()
{
    if (m_compte->count() == 0) {
        avertir(this, QStringLiteral("Cr\u00e9ez d'abord un compte (bouton \u00ab + Compte \u00bb)."));
        return;
    }
    if (m_montant->value() <= 0.0) {
        avertir(this, QStringLiteral("Le montant doit \u00eatre sup\u00e9rieur \u00e0 0."));
        return;
    }
    QDialog::accept();
}

// ============================================================================
//  DialogRecurrence
// ============================================================================
DialogRecurrence::DialogRecurrence(const QVector<Compte>& comptes, const QVector<CategorieBudget>& categories,
                                   QWidget* parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Transaction r\u00e9currente"));
    m_libelle = new QLineEdit(this);
    m_libelle->setPlaceholderText(QStringLiteral("ex. Loyer"));
    m_type = creerComboType(this);
    m_compte = creerComboComptes(comptes, this);
    m_categorie = creerComboCategories(categories, this);
    m_montant = creerChampMontant(this);
    m_frequence = new QComboBox(this);
    m_frequence->addItem(QStringLiteral("Hebdomadaire"), static_cast<int>(FrequenceRecurrence::Hebdomadaire));
    m_frequence->addItem(QStringLiteral("Mensuelle"), static_cast<int>(FrequenceRecurrence::Mensuelle));
    m_frequence->addItem(QStringLiteral("Annuelle"), static_cast<int>(FrequenceRecurrence::Annuelle));
    m_frequence->setCurrentIndex(1);
    m_echeance = new QDateEdit(QDate::currentDate(), this);
    m_echeance->setCalendarPopup(true);
    m_echeance->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    QFormLayout* form = new QFormLayout;
    form->addRow(QStringLiteral("Libell\u00e9"), m_libelle);
    form->addRow(QStringLiteral("Type"), m_type);
    form->addRow(QStringLiteral("Montant"), m_montant);
    form->addRow(QStringLiteral("Compte"), m_compte);
    form->addRow(QStringLiteral("Cat\u00e9gorie"), m_categorie);
    form->addRow(QStringLiteral("Fr\u00e9quence"), m_frequence);
    form->addRow(QStringLiteral("Prochaine \u00e9ch\u00e9ance"), m_echeance);
    assembler(this, form);
}

void DialogRecurrence::setRecurrence(const TransactionRecurrente& r)
{
    m_id = r.id;
    m_active = r.active;
    m_libelle->setText(r.libelle);
    selectionnerParDonnee(m_type, static_cast<int>(r.type));
    selectionnerParDonnee(m_compte, r.compteId);
    selectionnerParDonnee(m_categorie, r.categorieId);
    m_montant->setValue(r.montant);
    selectionnerParDonnee(m_frequence, static_cast<int>(r.frequence));
    m_echeance->setDate(r.prochaineEcheance);
    setWindowTitle(QStringLiteral("Modifier la r\u00e9currence"));
}

TransactionRecurrente DialogRecurrence::recurrence() const
{
    TransactionRecurrente r;
    r.id = m_id;
    r.active = m_active;
    r.libelle = m_libelle->text().trimmed();
    r.type = static_cast<TypeTransaction>(m_type->currentData().toInt());
    r.compteId = m_compte->currentData().toInt();
    r.categorieId = m_categorie->currentData().toInt();
    r.montant = m_montant->value();
    r.frequence = static_cast<FrequenceRecurrence>(m_frequence->currentData().toInt());
    r.prochaineEcheance = m_echeance->date();
    return r;
}

void DialogRecurrence::accept()
{
    if (m_libelle->text().trimmed().isEmpty()) {
        avertir(this, QStringLiteral("Le libell\u00e9 est obligatoire."));
        return;
    }
    if (m_compte->count() == 0) {
        avertir(this, QStringLiteral("Cr\u00e9ez d'abord un compte."));
        return;
    }
    if (m_montant->value() <= 0.0) {
        avertir(this, QStringLiteral("Le montant doit \u00eatre sup\u00e9rieur \u00e0 0."));
        return;
    }
    QDialog::accept();
}
