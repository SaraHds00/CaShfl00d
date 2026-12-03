#include "mainwindow.h"

#include "actions.h"
#include "format.h"
#include "pages.h"
#include "theme.h"
#include "ui_helpers.h"

#include <QComboBox>
#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>

MainWindow::MainWindow(const QString& cheminBase, QWidget* parent)
    : QMainWindow(parent), m_ctrl(cheminBase)
{
    setWindowTitle(QStringLiteral("Ca$hfl00d"));
    resize(1280, 780);
    setMinimumSize(1000, 640);
    setStyleSheet(Theme::feuilleDeStyle());

    if (!m_ctrl.baseOuverte()) {
        QMessageBox::critical(this, QStringLiteral("Base de donn\u00e9es"),
                              QStringLiteral("Impossible d'ouvrir la base de donn\u00e9es :\n%1").arg(m_ctrl.derniereErreur()));
    }

    // --- zone centrale : barre laterale | pages ---
    QWidget* centre = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(centre);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(creerBarreLaterale());

    m_pages = new QStackedWidget(centre);
    m_listePages << new PageTableauDeBord(&m_ctrl) << new PageTransactions(&m_ctrl) << new PageComptes(&m_ctrl)
                 << new PageBudgets(&m_ctrl) << new PageRecurrences(&m_ctrl) << new PageDonnees(&m_ctrl);
    for (PageBase* p : m_listePages) {
        m_pages->addWidget(p);
        connect(p, SIGNAL(message(QString)), this, SLOT(afficherMessage(QString)));
    }
    layout->addWidget(m_pages, 1);
    setCentralWidget(centre);

    creerBarreOutils();

    // --- liaisons : toute modification de donnees rafraichit l'interface ---
    connect(&m_ctrl, SIGNAL(donneesActualisees()), this, SLOT(rafraichirTout()));
    connect(&m_ctrl, SIGNAL(erreurSurvenue(QString)), this, SLOT(afficherErreur(QString)));
    connect(m_menu, SIGNAL(currentRowChanged(int)), m_pages, SLOT(setCurrentIndex(int)));
    connect(m_comboAnnee, SIGNAL(currentIndexChanged(int)), this, SLOT(rafraichirTout()));
    connect(m_comboMois, SIGNAL(currentIndexChanged(int)), this, SLOT(rafraichirTout()));
    m_menu->setCurrentRow(0);

    // Echeances recurrentes dues depuis la derniere ouverture (rattrapage automatique).
    const int generees = m_ctrl.traiterEcheancesDues(QDate::currentDate());
    rafraichirTout();
    if (generees > 0) {
        afficherMessage(QStringLiteral("%1 transaction(s) g\u00e9n\u00e9r\u00e9e(s) par les \u00e9ch\u00e9ances dues.").arg(generees));
    } else if (m_ctrl.baseOuverte() && m_ctrl.getComptes().isEmpty()) {
        afficherMessage(QStringLiteral("Bienvenue ! Commencez par cr\u00e9er un compte (bouton \u00ab + Compte \u00bb)."));
    }
}

QWidget* MainWindow::creerBarreLaterale()
{
    QWidget* barre = new QWidget(this);
    barre->setObjectName(QStringLiteral("barreLaterale"));
    barre->setFixedWidth(240);
    QVBoxLayout* l = new QVBoxLayout(barre);
    l->setContentsMargins(14, 16, 14, 14);
    l->setSpacing(8);

    QLabel* logo = new QLabel(QStringLiteral("Ca$hfl00d"), barre);
    logo->setObjectName(QStringLiteral("logo"));
    l->addWidget(logo);
    l->addSpacing(6);

    m_menu = new QListWidget(barre);
    m_menu->setObjectName(QStringLiteral("menu"));
    m_menu->setFocusPolicy(Qt::NoFocus);
    const QStringList entrees = {
        QStringLiteral("Tableau de bord"), QStringLiteral("Transactions"), QStringLiteral("Comptes"),
        QStringLiteral("Budgets & cat\u00e9gories"), QStringLiteral("R\u00e9currences & \u00e9ch\u00e9ances"),
        QStringLiteral("Donn\u00e9es & outils") };
    m_menu->addItems(entrees);
    for (int i = 0; i < m_menu->count(); ++i) m_menu->item(i)->setSizeHint(QSize(0, 38));
    m_menu->setFixedHeight(entrees.size() * 38 + 8);
    m_menu->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_menu->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    l->addWidget(m_menu);

    l->addSpacing(8);
    QLabel* titreComptes = new QLabel(QStringLiteral("MES COMPTES"), barre);
    titreComptes->setObjectName(QStringLiteral("titreSection"));
    l->addWidget(titreComptes);
    m_listeComptes = new QListWidget(barre);
    m_listeComptes->setObjectName(QStringLiteral("listeComptes"));
    m_listeComptes->setFocusPolicy(Qt::NoFocus);
    m_listeComptes->setSelectionMode(QAbstractItemView::NoSelection);
    m_listeComptes->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    l->addWidget(m_listeComptes, 1);

    QFrame* cadre = new QFrame(barre);
    cadre->setObjectName(QStringLiteral("patrimoine"));
    QVBoxLayout* lp = new QVBoxLayout(cadre);
    lp->setContentsMargins(12, 10, 12, 10);
    QLabel* tp = new QLabel(QStringLiteral("PATRIMOINE TOTAL"), cadre);
    tp->setObjectName(QStringLiteral("titreSection"));
    m_patrimoine = new QLabel(cadre);
    m_patrimoine->setObjectName(QStringLiteral("valeurPatrimoine"));
    lp->addWidget(tp);
    lp->addWidget(m_patrimoine);
    l->addWidget(cadre);
    return barre;
}

void MainWindow::creerBarreOutils()
{
    QToolBar* barre = addToolBar(QStringLiteral("Actions rapides"));
    barre->setMovable(false);
    barre->setFloatable(false);

    QPushButton* bT = creerBouton(QStringLiteral("+ Nouvelle transaction"), QStringLiteral("primaire"));
    QPushButton* bC = creerBouton(QStringLiteral("+ Compte"));
    QPushButton* bB = creerBouton(QStringLiteral("+ Budget / Cat\u00e9gorie"));
    connect(bT, SIGNAL(clicked()), this, SLOT(nouvelleTransaction()));
    connect(bC, SIGNAL(clicked()), this, SLOT(nouveauCompte()));
    connect(bB, SIGNAL(clicked()), this, SLOT(nouvelleCategorie()));
    barre->addWidget(bT);
    barre->addWidget(bC);
    barre->addWidget(bB);

    QWidget* ressort = new QWidget;
    ressort->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    barre->addWidget(ressort);

    barre->addWidget(new QLabel(QStringLiteral("P\u00e9riode :  ")));
    m_comboMois = new QComboBox;
    for (int m = 1; m <= 12; ++m) m_comboMois->addItem(nomMois(m), m);
    m_comboAnnee = new QComboBox;
    const int courante = QDate::currentDate().year();
    for (int a = courante - 5; a <= courante + 2; ++a) m_comboAnnee->addItem(QString::number(a), a);
    m_comboMois->setCurrentIndex(QDate::currentDate().month() - 1);
    m_comboAnnee->setCurrentIndex(m_comboAnnee->findData(courante));
    barre->addWidget(m_comboMois);
    barre->addWidget(m_comboAnnee);
}

int MainWindow::annee() const { return m_comboAnnee->currentData().toInt(); }
int MainWindow::mois() const { return m_comboMois->currentData().toInt(); }

void MainWindow::afficherPage(int index) { m_menu->setCurrentRow(index); }

void MainWindow::rafraichirTout()
{
    // Resume des comptes et patrimoine (barre laterale).
    m_listeComptes->clear();
    for (const Compte& c : m_ctrl.getComptes()) {
        const double solde = m_ctrl.calculerSoldeCompte(c.id);
        QListWidgetItem* it = new QListWidgetItem(QStringLiteral("%1\n%2").arg(c.nom, formatMontant(solde)));
        if (solde < 0) it->setForeground(QColor(QStringLiteral("#fca5a5")));
        m_listeComptes->addItem(it);
    }
    m_patrimoine->setText(formatMontant(m_ctrl.calculerSoldeTotal()));

    for (PageBase* p : m_listePages) p->rafraichir(annee(), mois());
}

void MainWindow::nouvelleTransaction()
{
    if (Actions::ajouterTransaction(&m_ctrl, this)) afficherMessage(QStringLiteral("Transaction enregistr\u00e9e."));
}

void MainWindow::nouveauCompte()
{
    if (Actions::ajouterCompte(&m_ctrl, this)) afficherMessage(QStringLiteral("Compte cr\u00e9\u00e9."));
}

void MainWindow::nouvelleCategorie()
{
    if (Actions::ajouterCategorie(&m_ctrl, this)) afficherMessage(QStringLiteral("Cat\u00e9gorie enregistr\u00e9e."));
}

void MainWindow::afficherMessage(const QString& texte) { statusBar()->showMessage(texte, 5000); }

void MainWindow::afficherErreur(const QString& texte)
{
    statusBar()->showMessage(QStringLiteral("\u26A0 ") + texte, 8000);
}
