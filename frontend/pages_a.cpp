#include "pages.h"

#include "actions.h"
#include "format.h"
#include "ui_helpers.h"

#include <QComboBox>
#include <QDate>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {

// Cree un item de tableau (non editable) ; couleur facultative.
QTableWidgetItem* creerItem(const QString& texte, const QColor& couleur = QColor(),
                            Qt::Alignment alignement = Qt::AlignLeft | Qt::AlignVCenter)
{
    QTableWidgetItem* it = new QTableWidgetItem(texte);
    it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    it->setTextAlignment(alignement);
    if (couleur.isValid()) it->setForeground(couleur);
    return it;
}

QString montantSigne(const Transaction& t)
{
    return ((t.type == TypeTransaction::Revenu) ? QStringLiteral("+ ") : QStringLiteral("\u2212 ")) + formatMontant(t.montant);
}

QColor couleurMontant(const Transaction& t)
{
    return (t.type == TypeTransaction::Revenu) ? QColor(QStringLiteral("#059669")) : QColor(QStringLiteral("#dc2626"));
}

void configurerTable(QTableWidget* t)
{
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(40);
    t->horizontalHeader()->setHighlightSections(false);
}

QString texteCategorie(const Transaction& t)
{
    return t.categorieNom.isEmpty() ? QStringLiteral("\u2014") : QStringLiteral("\u25CF ") + t.categorieNom;
}

QColor couleurCategorie(const Transaction& t)
{
    return t.categorieNom.isEmpty() ? QColor() : QColor(t.categorieCouleur);
}

} // namespace

// ============================================================================
//  Page 1 : tableau de bord
// ============================================================================
PageTableauDeBord::PageTableauDeBord(FinanceController* c, QWidget* parent) : PageBase(c, parent)
{
    QVBoxLayout* exterieur = new QVBoxLayout(this);
    exterieur->setContentsMargins(0, 0, 0, 0);
    QScrollArea* defilement = new QScrollArea(this);
    defilement->setWidgetResizable(true);
    defilement->setFrameShape(QFrame::NoFrame);
    exterieur->addWidget(defilement);

    QWidget* contenu = new QWidget;
    defilement->setWidget(contenu);
    QVBoxLayout* principal = new QVBoxLayout(contenu);
    principal->setContentsMargins(28, 24, 28, 24);
    principal->setSpacing(16);

    QLabel* titre = new QLabel(QStringLiteral("Tableau de bord financier"), contenu);
    titre->setObjectName(QStringLiteral("titrePage"));
    QLabel* sousTitre = new QLabel(QStringLiteral("Synth\u00e8se en temps r\u00e9el de vos comptes, d\u00e9penses par cat\u00e9gorie et plafonds budg\u00e9taires."), contenu);
    sousTitre->setObjectName(QStringLiteral("sousTitre"));
    principal->addWidget(titre);
    principal->addWidget(sousTitre);

    // --- 4 cartes KPI : titre, valeur, note ---
    QHBoxLayout* kpis = new QHBoxLayout;
    kpis->setSpacing(14);
    auto creerKpi = [&](const QString& titreKpi, const QString& note, QLabel*& valeur) {
        QFrame* carte = creerCarte(contenu);
        QVBoxLayout* l = new QVBoxLayout(carte);
        l->setContentsMargins(16, 14, 16, 14);
        l->setSpacing(4);
        QLabel* t = new QLabel(titreKpi, carte);
        t->setObjectName(QStringLiteral("titreKpi"));
        valeur = new QLabel(QStringLiteral("\u2014"), carte);
        valeur->setObjectName(QStringLiteral("valeurKpi"));
        QLabel* n = new QLabel(note, carte);
        n->setObjectName(QStringLiteral("noteKpi"));
        if (note.startsWith(QStringLiteral("\u2713"))) n->setStyleSheet(QStringLiteral("color:#059669;"));
        l->addWidget(t);
        l->addWidget(valeur);
        l->addWidget(n);
        kpis->addWidget(carte, 1);
    };
    creerKpi(QStringLiteral("SOLDE GLOBAL"), QStringLiteral("\u2713 Synchronis\u00e9 SQLite"), m_kpiSolde);
    creerKpi(QStringLiteral("REVENUS DU MOIS"), QStringLiteral("Entr\u00e9es enregistr\u00e9es"), m_kpiRevenus);
    creerKpi(QStringLiteral("D\u00c9PENSES DU MOIS"), QStringLiteral("Sorties enregistr\u00e9es"), m_kpiDepenses);
    creerKpi(QStringLiteral("BUDGETS EN ALERTE"), QStringLiteral("Plafonds \u2265 85 % atteints"), m_kpiAlertes);
    principal->addLayout(kpis);

    // --- repartition (gauche) + plafonds (droite) ---
    QHBoxLayout* milieu = new QHBoxLayout;
    milieu->setSpacing(14);
    auto creerCarteListe = [&](const QString& titreCarte, QVBoxLayout*& liste) {
        QFrame* carte = creerCarte(contenu);
        QVBoxLayout* l = new QVBoxLayout(carte);
        l->setContentsMargins(18, 16, 18, 16);
        l->setSpacing(10);
        QLabel* t = new QLabel(titreCarte, carte);
        t->setObjectName(QStringLiteral("titreCarte"));
        l->addWidget(t);
        liste = new QVBoxLayout;
        liste->setSpacing(8);
        l->addLayout(liste);
        l->addStretch(1);
        milieu->addWidget(carte, 1);
    };
    creerCarteListe(QStringLiteral("R\u00e9partition des D\u00e9penses par Cat\u00e9gorie"), m_repartition);
    creerCarteListe(QStringLiteral("\u00c9tat des Plafonds Budg\u00e9taires"), m_budgets);
    principal->addLayout(milieu);

    // --- 5 dernieres operations ---
    QFrame* carteOps = creerCarte(contenu);
    QVBoxLayout* lo = new QVBoxLayout(carteOps);
    lo->setContentsMargins(18, 16, 18, 16);
    QHBoxLayout* enteteOps = new QHBoxLayout;
    QLabel* tOps = new QLabel(QStringLiteral("5 Derni\u00e8res Op\u00e9rations"), carteOps);
    tOps->setObjectName(QStringLiteral("titreCarte"));
    QPushButton* voirTout = creerBouton(QStringLiteral("Voir tout \u2192"), QStringLiteral("lien"), carteOps);
    connect(voirTout, &QPushButton::clicked, this, [this]() { emit naviguer(1); });
    enteteOps->addWidget(tOps);
    enteteOps->addStretch(1);
    enteteOps->addWidget(voirTout);
    lo->addLayout(enteteOps);

    m_dernieres = new QTableWidget(0, 5, carteOps);
    m_dernieres->setObjectName(QStringLiteral("tableApercu"));
    m_dernieres->setHorizontalHeaderLabels({ QStringLiteral("Date"), QStringLiteral("Compte"), QStringLiteral("Cat\u00e9gorie"),
                                             QStringLiteral("Description"), QStringLiteral("Montant") });
    configurerTable(m_dernieres);
    m_dernieres->setFocusPolicy(Qt::NoFocus);
    m_dernieres->setSelectionMode(QAbstractItemView::NoSelection);
    m_dernieres->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_dernieres->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_dernieres->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_dernieres->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_dernieres->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_dernieres->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    lo->addWidget(m_dernieres);
    principal->addWidget(carteOps);
    principal->addStretch(1);
}

void PageTableauDeBord::rafraichir(int annee, int mois)
{
    const double solde = m_ctrl->calculerSoldeTotal();
    const BilanPeriode bilan = m_ctrl->calculerBilanMois(annee, mois);
    m_kpiSolde->setText(formatMontant(solde));
    m_kpiSolde->setStyleSheet(QStringLiteral("color:%1;").arg(solde < 0 ? "#dc2626" : "#111827"));
    m_kpiRevenus->setText(QStringLiteral("+ ") + formatMontant(bilan.totalRevenus));
    m_kpiRevenus->setStyleSheet(QStringLiteral("color:#2563eb;"));
    m_kpiDepenses->setText(QStringLiteral("- ") + formatMontant(bilan.totalDepenses));
    m_kpiDepenses->setStyleSheet(QStringLiteral("color:#e11d48;"));

    // --- repartition des depenses du mois par categorie ---
    viderLayout(m_repartition);
    const QDate debut(annee, mois, 1);
    const QDate fin = debut.addMonths(1).addDays(-1);
    const QVector<RepartitionCategorie> parts = m_ctrl->calculerRepartitionDepenses(debut, fin);
    for (const RepartitionCategorie& r : parts) {
        QHBoxLayout* ligne = new QHBoxLayout;
        QLabel* nom = new QLabel(QStringLiteral("<span style='color:%1'>\u25CF</span>&nbsp; %2")
                                     .arg(r.codeCouleur.isEmpty() ? QStringLiteral("#6b7280") : r.codeCouleur,
                                          r.nomCategorie.isEmpty() ? QStringLiteral("Sans cat\u00e9gorie") : r.nomCategorie.toHtmlEscaped()));
        QLabel* montant = new QLabel(QStringLiteral("<b>%1 (%2 %)</b>").arg(formatMontant(r.montantTotal)).arg(qRound(r.pourcentage)));
        ligne->addWidget(nom);
        ligne->addStretch(1);
        ligne->addWidget(montant);
        m_repartition->addLayout(ligne);
        QProgressBar* b = new QProgressBar;
        b->setRange(0, 100);
        b->setValue(qRound(r.pourcentage));
        b->setTextVisible(false);
        b->setFixedHeight(8);
        b->setStyleSheet(styleBarreCouleur(r.codeCouleur.isEmpty() ? QStringLiteral("#6b7280") : r.codeCouleur));
        m_repartition->addWidget(b);
    }
    if (parts.isEmpty()) {
        QLabel* vide = new QLabel(QStringLiteral("Aucune d\u00e9pense enregistr\u00e9e sur cette p\u00e9riode."));
        vide->setObjectName(QStringLiteral("sousTitre"));
        m_repartition->addWidget(vide);
    }

    // --- etat des plafonds budgetaires ---
    viderLayout(m_budgets);
    int alertes = 0;
    int nbBudgets = 0;
    const QVector<EtatBudget> etats = m_ctrl->calculerEtatsBudgetsMois(annee, mois);
    for (const EtatBudget& e : etats) {
        if (e.plafondMensuel <= 0.0) continue;
        ++nbBudgets;
        if (e.statut != QLatin1String("normal")) ++alertes;
        QHBoxLayout* ligne = new QHBoxLayout;
        QLabel* nom = new QLabel(QStringLiteral("<b>%1</b>").arg(e.nomCategorie.toHtmlEscaped()));
        QLabel* valeurs = new QLabel(QStringLiteral("%1 / %2").arg(formatMontant(e.depensesMois), formatMontant(e.plafondMensuel)));
        valeurs->setObjectName(QStringLiteral("sousTitre"));
        ligne->addWidget(nom);
        ligne->addStretch(1);
        ligne->addWidget(valeurs);
        m_budgets->addLayout(ligne);
        QProgressBar* b = new QProgressBar;
        b->setRange(0, 100);
        b->setValue(qMin(100, qRound(e.tauxConsommation)));
        b->setTextVisible(false);
        b->setFixedHeight(8);
        b->setStyleSheet(styleBarre(e.statut));
        m_budgets->addWidget(b);
    }
    if (nbBudgets == 0) {
        QLabel* vide = new QLabel(QStringLiteral("Aucun budget d\u00e9fini.\nAjoutez un plafond mensuel \u00e0 une cat\u00e9gorie."));
        vide->setObjectName(QStringLiteral("sousTitre"));
        m_budgets->addWidget(vide);
    }
    m_kpiAlertes->setText(alertes == 0 ? QStringLiteral("Aucune alerte")
                                       : (alertes == 1 ? QStringLiteral("1 Alerte") : QStringLiteral("%1 Alertes").arg(alertes)));
    m_kpiAlertes->setStyleSheet(QStringLiteral("color:%1;").arg(alertes == 0 ? "#059669" : "#d97706"));

    // --- 5 dernieres operations ---
    const QVector<Transaction> toutes = m_ctrl->getTransactions();     // deja triees : plus recentes d'abord
    const int n = qMin(5, toutes.size());
    for (int r = 0; r < m_dernieres->rowCount(); ++r) {        // retire les anciennes pastilles
        if (QWidget* ancien = m_dernieres->cellWidget(r, 2)) {
            ancien->hide();
            m_dernieres->removeCellWidget(r, 2);
        }
    }
    m_dernieres->clearContents();
    m_dernieres->setRowCount(n);
    for (int i = 0; i < n; ++i) {
        const Transaction& t = toutes.at(i);
        m_dernieres->setItem(i, 0, creerItem(t.date.toString(QStringLiteral("dd/MM/yyyy"))));
        m_dernieres->setItem(i, 1, creerItem(t.compteNom));
        if (t.categorieNom.isEmpty()) {
            m_dernieres->setItem(i, 2, creerItem(QStringLiteral("\u2014")));
        } else {
            QWidget* cellule = new QWidget;
            QHBoxLayout* lc = new QHBoxLayout(cellule);
            lc->setContentsMargins(4, 0, 4, 0);
            QLabel* pastille = new QLabel(QStringLiteral("\u25CF ") + t.categorieNom);
            pastille->setStyleSheet(stylePastille(t.categorieCouleur));
            lc->addWidget(pastille, 0, Qt::AlignVCenter);
            lc->addStretch(1);
            m_dernieres->setCellWidget(i, 2, cellule);
        }
        m_dernieres->setItem(i, 3, creerItem(t.description.isEmpty() ? QStringLiteral("\u2014") : t.description));
        m_dernieres->setItem(i, 4, creerItem(montantSigne(t), couleurMontant(t), Qt::AlignRight | Qt::AlignVCenter));
    }
    // Hauteur exacte (pas de defilement interne : c'est la page qui defile).
    m_dernieres->setFixedHeight(m_dernieres->horizontalHeader()->height() + qMax(1, n) * m_dernieres->verticalHeader()->defaultSectionSize() + 4);
}

// ============================================================================
//  Page 2 : transactions (recherche et filtres en temps reel)
// ============================================================================
PageTransactions::PageTransactions(FinanceController* c, QWidget* parent) : PageBase(c, parent)
{
    QVBoxLayout* principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 20, 24, 20);
    principal->setSpacing(12);

    QHBoxLayout* entete = new QHBoxLayout;
    QLabel* titre = new QLabel(QStringLiteral("Transactions"), this);
    titre->setObjectName(QStringLiteral("titrePage"));
    entete->addWidget(titre);
    entete->addStretch(1);
    QPushButton* nouvelle = creerBouton(QStringLiteral("+ Nouvelle transaction"), QStringLiteral("primaire"), this);
    connect(nouvelle, SIGNAL(clicked()), this, SLOT(nouvelleTransaction()));
    entete->addWidget(nouvelle);
    principal->addLayout(entete);

    // --- filtres ---
    QHBoxLayout* filtres = new QHBoxLayout;
    m_recherche = new QLineEdit(this);
    m_recherche->setPlaceholderText(QStringLiteral("Rechercher (description, cat\u00e9gorie, compte, montant)\u2026"));
    m_recherche->setClearButtonEnabled(true);
    m_compte = new QComboBox(this);
    m_categorie = new QComboBox(this);
    m_type = new QComboBox(this);
    m_type->addItem(QStringLiteral("Tous les types"), -1);
    m_type->addItem(QStringLiteral("D\u00e9penses"), static_cast<int>(TypeTransaction::Depense));
    m_type->addItem(QStringLiteral("Revenus"), static_cast<int>(TypeTransaction::Revenu));
    m_mois = new QComboBox(this);
    m_mois->addItem(QStringLiteral("Tous les mois"), 0);
    for (int m = 1; m <= 12; ++m) m_mois->addItem(nomMois(m), m);
    m_annee = new QComboBox(this);
    m_annee->addItem(QStringLiteral("Toutes les ann\u00e9es"), 0);
    const int courante = QDate::currentDate().year();
    for (int a = courante + 1; a >= courante - 5; --a) m_annee->addItem(QString::number(a), a);

    principal->addWidget(m_recherche);                  // recherche sur toute la largeur
    filtres->addWidget(m_compte, 1);
    filtres->addWidget(m_categorie, 1);
    filtres->addWidget(m_type, 1);
    filtres->addWidget(m_mois, 1);
    filtres->addWidget(m_annee, 1);
    principal->addLayout(filtres);

    connect(m_recherche, SIGNAL(textChanged(QString)), this, SLOT(appliquerFiltres()));
    QComboBox* combos[] = { m_compte, m_categorie, m_type, m_mois, m_annee };
    for (QComboBox* combo : combos) connect(combo, SIGNAL(currentIndexChanged(int)), this, SLOT(appliquerFiltres()));
    connect(m_annee, SIGNAL(currentIndexChanged(int)), this, SLOT(majEtatMois()));

    // --- tableau ---
    m_table = new QTableWidget(0, 7, this);
    m_table->setHorizontalHeaderLabels({ QStringLiteral("Date"), QStringLiteral("Description"), QStringLiteral("Compte"),
                                         QStringLiteral("Cat\u00e9gorie"), QStringLiteral("Type"),
                                         QStringLiteral("Montant"), QStringLiteral("Actions") });
    configurerTable(m_table);
    QHeaderView* h = m_table->horizontalHeader();
    h->setSectionResizeMode(1, QHeaderView::Stretch);
    for (int col : { 0, 2, 3, 4, 5, 6 }) h->setSectionResizeMode(col, QHeaderView::ResizeToContents);
    principal->addWidget(m_table, 1);

    m_resume = new QLabel(this);
    m_resume->setObjectName(QStringLiteral("sousTitre"));
    principal->addWidget(m_resume);
}

void PageTransactions::majEtatMois()
{
    // Le filtre par mois n'a de sens qu'avec une annee choisie.
    const bool anneeChoisie = m_annee->currentData().toInt() > 0;
    m_mois->setEnabled(anneeChoisie);
    if (!anneeChoisie && m_mois->currentIndex() != 0) m_mois->setCurrentIndex(0);
}

void PageTransactions::remplirListes()
{
    // Recharge les listes de comptes et de categories en conservant la selection.
    const int compteChoisi = m_compte->currentData().isValid() ? m_compte->currentData().toInt() : -1;
    const int catChoisie = m_categorie->currentData().isValid() ? m_categorie->currentData().toInt() : -1;

    m_compte->clear();
    m_compte->addItem(QStringLiteral("Tous les comptes"), -1);
    for (const Compte& c : m_ctrl->getComptes()) m_compte->addItem(c.nom, c.id);
    m_categorie->clear();
    m_categorie->addItem(QStringLiteral("Toutes les cat\u00e9gories"), -1);
    m_categorie->addItem(QStringLiteral("(Sans cat\u00e9gorie)"), 0);
    for (const CategorieBudget& c : m_ctrl->getCategories()) m_categorie->addItem(c.nom, c.id);

    int i = m_compte->findData(compteChoisi);
    m_compte->setCurrentIndex(i >= 0 ? i : 0);
    i = m_categorie->findData(catChoisie);
    m_categorie->setCurrentIndex(i >= 0 ? i : 0);
}

void PageTransactions::rafraichir(int annee, int mois)
{
    m_bloque = true;                                    // pas de recalcul pendant la reconstruction des listes
    remplirListes();
    if (!m_initialisee || annee != m_periodeAnnee || mois != m_periodeMois) {   // la page suit la periode globale
        m_initialisee = true;
        m_periodeAnnee = annee;
        m_periodeMois = mois;
        int i = m_annee->findData(annee);
        if (i >= 0) m_annee->setCurrentIndex(i);
        m_mois->setCurrentIndex(m_mois->findData(mois));
    }
    majEtatMois();
    m_bloque = false;
    appliquerFiltres();
}

void PageTransactions::appliquerFiltres()
{
    if (m_bloque) return;

    const int annee = m_annee->currentData().toInt();
    const int mois = m_mois->currentData().toInt();
    QDate debut, fin;
    if (annee > 0) {
        debut = QDate(annee, mois > 0 ? mois : 1, 1);
        fin = (mois > 0 ? debut.addMonths(1) : debut.addYears(1)).addDays(-1);
    }
    const int typeChoisi = m_type->currentData().toInt();
    const QVector<Transaction> liste = m_ctrl->filtrerTransactions(
        m_compte->currentData().toInt(), m_categorie->currentData().toInt(),
        typeChoisi >= 0, static_cast<TypeTransaction>(typeChoisi >= 0 ? typeChoisi : 0),
        debut, fin, m_recherche->text());

    m_table->setRowCount(liste.size());
    double revenus = 0.0, depenses = 0.0;
    for (int r = 0; r < liste.size(); ++r) {
        const Transaction& t = liste.at(r);
        ((t.type == TypeTransaction::Revenu) ? revenus : depenses) += t.montant;
        m_table->setItem(r, 0, creerItem(t.date.toString(QStringLiteral("dd/MM/yyyy"))));
        m_table->setItem(r, 1, creerItem(((t.recurrenceId > 0) ? QStringLiteral("\u21BB ") : QString())
                                         + (t.description.isEmpty() ? QStringLiteral("\u2014") : t.description)));
        m_table->setItem(r, 2, creerItem(t.compteNom));
        m_table->setItem(r, 3, creerItem(texteCategorie(t), couleurCategorie(t)));
        m_table->setItem(r, 4, creerItem((t.type == TypeTransaction::Revenu) ? QStringLiteral("Revenu") : QStringLiteral("D\u00e9pense")));
        m_table->setItem(r, 5, creerItem(montantSigne(t), couleurMontant(t), Qt::AlignRight | Qt::AlignVCenter));

        QWidget* cellule = new QWidget;
        QHBoxLayout* l = new QHBoxLayout(cellule);
        l->setContentsMargins(4, 2, 4, 2);
        l->setSpacing(6);
        QPushButton* modifier = creerBouton(QStringLiteral("Modifier"), QStringLiteral("petit"), cellule);
        QPushButton* supprimer = creerBouton(QStringLiteral("Supprimer"), QStringLiteral("danger"), cellule);
        supprimer->setStyleSheet(QStringLiteral("padding:3px 8px;"));
        l->addWidget(modifier);
        l->addWidget(supprimer);
        m_table->setCellWidget(r, 6, cellule);
        connect(modifier, &QPushButton::clicked, this, [this, t]() {
            if (Actions::modifierTransaction(m_ctrl, this, t)) emit message(QStringLiteral("Transaction modifi\u00e9e."));
        });
        connect(supprimer, &QPushButton::clicked, this, [this, t]() {
            if (Actions::supprimerTransaction(m_ctrl, this, t)) emit message(QStringLiteral("Transaction supprim\u00e9e."));
        });
    }
    m_resume->setText(QStringLiteral("%1 transaction(s)  \u00b7  Revenus : %2  \u00b7  D\u00e9penses : %3")
                          .arg(liste.size()).arg(formatMontant(revenus), formatMontant(depenses)));
}

void PageTransactions::nouvelleTransaction()
{
    if (Actions::ajouterTransaction(m_ctrl, this)) emit message(QStringLiteral("Transaction enregistr\u00e9e."));
}

// ============================================================================
//  Page 3 : comptes (cartes + reorganisation haut/bas)
// ============================================================================
PageComptes::PageComptes(FinanceController* c, QWidget* parent) : PageBase(c, parent)
{
    QVBoxLayout* principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 20, 24, 20);
    principal->setSpacing(12);

    QHBoxLayout* entete = new QHBoxLayout;
    QLabel* titre = new QLabel(QStringLiteral("Comptes"), this);
    titre->setObjectName(QStringLiteral("titrePage"));
    entete->addWidget(titre);
    entete->addStretch(1);
    QPushButton* nouveau = creerBouton(QStringLiteral("+ Nouveau compte"), QStringLiteral("primaire"), this);
    connect(nouveau, SIGNAL(clicked()), this, SLOT(nouveauCompte()));
    entete->addWidget(nouveau);
    principal->addLayout(entete);

    QScrollArea* zone = new QScrollArea(this);
    zone->setWidgetResizable(true);
    zone->setFrameShape(QFrame::NoFrame);
    QWidget* contenu = new QWidget;
    QVBoxLayout* colonne = new QVBoxLayout(contenu);
    colonne->setContentsMargins(0, 0, 0, 0);
    m_grille = new QGridLayout;
    m_grille->setSpacing(14);
    colonne->addLayout(m_grille);
    m_vide = new QLabel(QStringLiteral("Aucun compte pour le moment.\nCliquez sur \u00ab + Nouveau compte \u00bb pour commencer."), contenu);
    m_vide->setObjectName(QStringLiteral("sousTitre"));
    colonne->addWidget(m_vide);
    colonne->addStretch(1);
    zone->setWidget(contenu);
    principal->addWidget(zone, 1);
}

void PageComptes::nouveauCompte()
{
    if (Actions::ajouterCompte(m_ctrl, this)) emit message(QStringLiteral("Compte cr\u00e9\u00e9."));
}

void PageComptes::rafraichir(int, int)
{
    viderLayout(m_grille);
    const QVector<Compte> comptes = m_ctrl->getComptes();
    m_vide->setVisible(comptes.isEmpty());

    const int colonnes = 3;
    for (int i = 0; i < comptes.size(); ++i) {
        const Compte& cpt = comptes.at(i);
        const double actuel = m_ctrl->calculerSoldeCompte(cpt.id);

        QFrame* carte = creerCarte();
        QVBoxLayout* l = new QVBoxLayout(carte);
        l->setContentsMargins(16, 14, 16, 14);
        l->setSpacing(4);

        QString typeTexte;
        switch (cpt.type) {
        case TypeCompte::MtnMobileMoney: typeTexte = QStringLiteral("Mobile Money"); break;
        case TypeCompte::Epargne:        typeTexte = QStringLiteral("\u00c9pargne"); break;
        case TypeCompte::Portefeuille:   typeTexte = QStringLiteral("Portefeuille"); break;
        case TypeCompte::Banque:         typeTexte = QStringLiteral("Banque"); break;
        case TypeCompte::Autre:          typeTexte = QStringLiteral("Autre"); break;
        }
        QLabel* nom = new QLabel(QStringLiteral("<b style='font-size:15px'>%1</b>").arg(cpt.nom.toHtmlEscaped()));
        QLabel* type = new QLabel(typeTexte);
        type->setObjectName(QStringLiteral("sousTitre"));
        QLabel* initial = new QLabel(QStringLiteral("Solde initial : %1").arg(formatMontant(cpt.soldeInitial)));
        initial->setObjectName(QStringLiteral("sousTitre"));
        QLabel* solde = new QLabel(formatMontant(actuel));
        solde->setObjectName(QStringLiteral("valeurKpi"));
        solde->setStyleSheet(QStringLiteral("color:%1;").arg(actuel < 0 ? "#dc2626" : "#111827"));
        l->addWidget(nom);
        l->addWidget(type);
        l->addSpacing(6);
        l->addWidget(solde);
        l->addWidget(initial);
        l->addSpacing(8);

        QHBoxLayout* boutons = new QHBoxLayout;
        boutons->setSpacing(6);
        QPushButton* haut = creerBouton(QStringLiteral("\u2191"), QStringLiteral("petit"));
        QPushButton* bas = creerBouton(QStringLiteral("\u2193"), QStringLiteral("petit"));
        haut->setEnabled(i > 0);
        bas->setEnabled(i < comptes.size() - 1);
        haut->setToolTip(QStringLiteral("Monter"));
        bas->setToolTip(QStringLiteral("Descendre"));
        QPushButton* modifier = creerBouton(QStringLiteral("Modifier"), QStringLiteral("petit"));
        QPushButton* supprimer = creerBouton(QStringLiteral("Supprimer"), QStringLiteral("danger"));
        supprimer->setStyleSheet(QStringLiteral("padding:3px 8px;"));
        boutons->addWidget(haut);
        boutons->addWidget(bas);
        boutons->addStretch(1);
        boutons->addWidget(modifier);
        boutons->addWidget(supprimer);
        l->addLayout(boutons);

        const int id = cpt.id;
        connect(haut, &QPushButton::clicked, this, [this, id]() {
            if (m_ctrl->deplacerCompte(id, true)) emit message(QStringLiteral("Ordre des comptes mis \u00e0 jour."));
        });
        connect(bas, &QPushButton::clicked, this, [this, id]() {
            if (m_ctrl->deplacerCompte(id, false)) emit message(QStringLiteral("Ordre des comptes mis \u00e0 jour."));
        });
        connect(modifier, &QPushButton::clicked, this, [this, cpt]() {
            if (Actions::modifierCompte(m_ctrl, this, cpt)) emit message(QStringLiteral("Compte modifi\u00e9."));
        });
        connect(supprimer, &QPushButton::clicked, this, [this, cpt]() {
            if (Actions::supprimerCompte(m_ctrl, this, cpt)) emit message(QStringLiteral("Compte supprim\u00e9."));
        });
        m_grille->addWidget(carte, i / colonnes, i % colonnes);
    }
    for (int col = 0; col < colonnes; ++col) m_grille->setColumnStretch(col, 1);
}
