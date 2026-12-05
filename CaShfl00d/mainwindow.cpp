#include "mainwindow.h"

#include "actions.h"
#include "format.h"
#include "pages.h"
#include "theme.h"
#include "ui_helpers.h"

#include <QComboBox>
#include <QDate>
#include <QHBoxLayout>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QColorDialog>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStyle>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>

MainWindow::MainWindow(const QString& cheminBase, QWidget* parent)
    : QMainWindow(parent), m_ctrl(cheminBase)
{
    setWindowTitle(QStringLiteral("Ca$hfl00d \u2014 Gestion Financi\u00e8re Personnelle (C++ / Qt %1 \u2022 SQLite)").arg(QT_VERSION_MAJOR));
    resize(1280, 780);
    setMinimumSize(1000, 640);
    const Theme::Reglages reglages = Theme::charger();          // theme et accent du dernier lancement
    m_sombre = reglages.sombre;
    m_accent = reglages.accent;
    setStyleSheet(Theme::feuilleDeStyle(m_sombre, m_accent));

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
        connect(p, SIGNAL(naviguer(int)), this, SLOT(afficherPage(int)));
    }
    layout->addWidget(m_pages, 1);
    setCentralWidget(centre);
    if (PageDonnees* donnees = qobject_cast<PageDonnees*>(m_listePages.at(5))) {
        connect(donnees, SIGNAL(themeDemande(bool)), this, SLOT(definirTheme(bool)));
        connect(donnees, SIGNAL(accentDemande(QString)), this, SLOT(definirAccent(QString)));
    }

    creerMenus();
    creerBarreOutils();
    creerBarreEtat();

    // --- liaisons : toute modification de donnees rafraichit l'interface ---
    connect(&m_ctrl, SIGNAL(donneesActualisees()), this, SLOT(rafraichirTout()));
    connect(&m_ctrl, SIGNAL(erreurSurvenue(QString)), this, SLOT(afficherErreur(QString)));
    connect(m_menu, SIGNAL(currentRowChanged(int)), m_pages, SLOT(setCurrentIndex(int)));
    connect(m_menu, SIGNAL(currentRowChanged(int)), this, SLOT(majMenuActif(int)));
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

namespace {

// Une entree du menu lateral : libelle + (pour les fonctions bonus) une pastille "Bonus".
QWidget* creerEntreeMenu(const QString& texte, bool bonus)
{
    QWidget* w = new QWidget;
    w->setObjectName(QStringLiteral("navItem"));
    w->setProperty("actif", false);
    w->setAttribute(Qt::WA_TransparentForMouseEvents);     // le clic revient a la liste
    QHBoxLayout* l = new QHBoxLayout(w);
    l->setContentsMargins(12, 0, 10, 0);
    QLabel* t = new QLabel(texte, w);
    t->setObjectName(QStringLiteral("navTexte"));
    t->setProperty("actif", false);
    l->addWidget(t);
    if (bonus) {
        QLabel* b = new QLabel(QStringLiteral("Bonus"), w);
        b->setObjectName(QStringLiteral("badgeBonus"));
        l->addWidget(b);
    }
    l->addStretch(1);
    return w;
}

void definirActif(QWidget* w, bool actif)
{
    QLabel* t = w->findChild<QLabel*>(QStringLiteral("navTexte"));
    w->setProperty("actif", actif);
    if (t) t->setProperty("actif", actif);
    w->style()->unpolish(w);
    w->style()->polish(w);
    if (t) {
        t->style()->unpolish(t);
        t->style()->polish(t);
    }
}

// Petite carte d'un compte : nom + type a gauche, solde (vert / rouge) a droite.
QWidget* creerCarteCompte(const Compte& c, double solde)
{
    QWidget* enveloppe = new QWidget;
    QVBoxLayout* le = new QVBoxLayout(enveloppe);
    le->setContentsMargins(0, 0, 0, 6);
    QFrame* carte = new QFrame(enveloppe);
    carte->setObjectName(QStringLiteral("carteCompte"));
    // Ligne 1 : nom du compte (toute la largeur, jamais coupe) ; ligne 2 : type a gauche, solde a droite.
    QVBoxLayout* l = new QVBoxLayout(carte);
    l->setContentsMargins(10, 7, 10, 7);
    l->setSpacing(1);
    QLabel* nom = new QLabel(c.nom, carte);
    nom->setObjectName(QStringLiteral("nomCompte"));
    nom->setToolTip(c.nom);
    QHBoxLayout* ligne = new QHBoxLayout;
    QLabel* type = new QLabel(nomTypeCompte(c.type), carte);
    type->setObjectName(QStringLiteral("typeCompte"));
    QLabel* montant = new QLabel(formatMontant(solde), carte);
    montant->setObjectName(QStringLiteral("soldeCompte"));
    definirTon(montant, solde < 0 ? "negatif" : "ok");
    ligne->addWidget(type);
    ligne->addStretch(1);
    ligne->addWidget(montant);
    l->addWidget(nom);
    l->addLayout(ligne);
    le->addWidget(carte);
    return enveloppe;
}

} // namespace

QWidget* MainWindow::creerBarreLaterale()
{
    QWidget* barre = new QWidget(this);
    barre->setObjectName(QStringLiteral("barreLaterale"));
    barre->setFixedWidth(240);
    QVBoxLayout* l = new QVBoxLayout(barre);
    l->setContentsMargins(14, 16, 14, 14);
    l->setSpacing(6);

    QLabel* titreNav = new QLabel(QStringLiteral("NAVIGATION"), barre);
    titreNav->setObjectName(QStringLiteral("titreSection"));
    l->addWidget(titreNav);

    m_menu = new QListWidget(barre);
    m_menu->setObjectName(QStringLiteral("menu"));
    m_menu->setFocusPolicy(Qt::NoFocus);
    const QStringList entrees = {
        QStringLiteral("Tableau de bord"), QStringLiteral("Transactions"), QStringLiteral("Comptes"),
        QStringLiteral("Budgets & Cat\u00e9gories"), QStringLiteral("R\u00e9currences"),
        QStringLiteral("Donn\u00e9es & Outils") };
    for (int i = 0; i < entrees.size(); ++i) {
        QListWidgetItem* it = new QListWidgetItem(m_menu);
        it->setSizeHint(QSize(0, 40));
        m_menu->setItemWidget(it, creerEntreeMenu(entrees.at(i), i == 4));   // 4 = Recurrences (bonus)
    }
    m_menu->setFixedHeight(entrees.size() * 40 + 6);
    m_menu->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_menu->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    l->addWidget(m_menu);

    l->addSpacing(10);
    QHBoxLayout* enteteComptes = new QHBoxLayout;
    QLabel* titreComptes = new QLabel(QStringLiteral("MES COMPTES ACTIFS"), barre);
    titreComptes->setObjectName(QStringLiteral("titreSection"));
    QPushButton* gerer = creerBouton(QStringLiteral("G\u00e9rer"), QStringLiteral("lien"), barre);
    connect(gerer, &QPushButton::clicked, this, [this]() { afficherPage(2); });
    enteteComptes->addWidget(titreComptes);
    enteteComptes->addStretch(1);
    enteteComptes->addWidget(gerer);
    l->addLayout(enteteComptes);

    m_listeComptes = new QListWidget(barre);
    m_listeComptes->setObjectName(QStringLiteral("listeComptes"));
    m_listeComptes->setFocusPolicy(Qt::NoFocus);
    m_listeComptes->setSelectionMode(QAbstractItemView::NoSelection);
    m_listeComptes->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_listeComptes->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    l->addWidget(m_listeComptes, 1);

    QFrame* cadre = new QFrame(barre);
    cadre->setObjectName(QStringLiteral("patrimoine"));
    QVBoxLayout* lp = new QVBoxLayout(cadre);
    lp->setContentsMargins(14, 12, 14, 12);
    QLabel* tp = new QLabel(QStringLiteral("PATRIMOINE TOTAL"), cadre);
    tp->setObjectName(QStringLiteral("titreSection"));
    m_patrimoine = new QLabel(cadre);
    m_patrimoine->setObjectName(QStringLiteral("valeurPatrimoine"));
    lp->addWidget(tp);
    lp->addWidget(m_patrimoine);
    l->addWidget(cadre);
    return barre;
}

void MainWindow::majMenuActif(int ligne)
{
    for (int i = 0; i < m_menu->count(); ++i) {
        QWidget* w = m_menu->itemWidget(m_menu->item(i));
        if (w) definirActif(w, i == ligne);
    }
}

void MainWindow::creerMenus()
{
    QMenu* fichier = menuBar()->addMenu(QStringLiteral("&Fichier"));
    PageDonnees* pageDonnees = qobject_cast<PageDonnees*>(m_listePages.at(5));
    if (pageDonnees) {
        QAction* importer = fichier->addAction(QStringLiteral("Importer des transactions\u2026"));
        connect(importer, SIGNAL(triggered()), pageDonnees, SLOT(importer()));
        QMenu* exporter = fichier->addMenu(QStringLiteral("Exporter"));
        connect(exporter->addAction(QStringLiteral("Au format CSV\u2026")), SIGNAL(triggered()), pageDonnees, SLOT(exporterCsv()));
        connect(exporter->addAction(QStringLiteral("Au format JSON\u2026")), SIGNAL(triggered()), pageDonnees, SLOT(exporterJson()));
        connect(exporter->addAction(QStringLiteral("Au format XML\u2026")), SIGNAL(triggered()), pageDonnees, SLOT(exporterXml()));
        fichier->addSeparator();
    }
    QAction* donnees = fichier->addAction(QStringLiteral("Donn\u00e9es && outils\u2026"));
    connect(donnees, &QAction::triggered, this, [this]() { afficherPage(5); });
    fichier->addSeparator();
    QAction* quitter = fichier->addAction(QStringLiteral("&Quitter"));
    quitter->setShortcut(QKeySequence::Quit);
    connect(quitter, &QAction::triggered, this, &QWidget::close);

    QMenu* affichage = menuBar()->addMenu(QStringLiteral("A&ffichage"));
    QActionGroup* groupeTheme = new QActionGroup(this);
    m_actionClair = affichage->addAction(QStringLiteral("Th\u00e8me &clair"));
    m_actionSombre = affichage->addAction(QStringLiteral("Th\u00e8me &sombre"));
    for (QAction* a : { m_actionClair, m_actionSombre }) {
        a->setCheckable(true);
        groupeTheme->addAction(a);
    }
    m_actionClair->setChecked(!m_sombre);
    m_actionSombre->setChecked(m_sombre);
    connect(m_actionClair, &QAction::triggered, this, [this]() { definirTheme(false); });
    connect(m_actionSombre, &QAction::triggered, this, [this]() { definirTheme(true); });
    affichage->addSeparator();
    QAction* accent = affichage->addAction(QStringLiteral("Couleur d'accentuation\u2026"));
    connect(accent, &QAction::triggered, this, &MainWindow::choisirAccent);
    QAction* defaut = affichage->addAction(QStringLiteral("Couleur par d\u00e9faut"));
    connect(defaut, &QAction::triggered, this, [this]() { definirAccent(QString()); });

    QMenu* aide = menuBar()->addMenu(QStringLiteral("&Aide"));
    QAction* manuel = aide->addAction(QStringLiteral("Manuel d'utilisation"));
    manuel->setShortcut(QKeySequence::HelpContents);
    connect(manuel, &QAction::triggered, this, &MainWindow::afficherManuel);
    QAction* apropos = aide->addAction(QStringLiteral("\u00c0 propos"));
    connect(apropos, &QAction::triggered, this, &MainWindow::afficherAPropos);
}

void MainWindow::creerBarreEtat()
{
    m_etat = new QLabel(this);
    statusBar()->addWidget(m_etat, 1);
    m_minuterie = new QTimer(this);
    m_minuterie->setSingleShot(true);
    connect(m_minuterie, SIGNAL(timeout()), this, SLOT(restaurerEtat()));
    restaurerEtat();
    QLabel* groupe = new QLabel(QStringLiteral("Groupe_18 \u2022 Ca$hfl00d v1.0"), this);
    groupe->setObjectName(QStringLiteral("etiquetteGroupe"));
    statusBar()->addPermanentWidget(groupe);
}

void MainWindow::restaurerEtat()
{
    m_etat->setText(m_ctrl.baseOuverte()
                        ? QStringLiteral("<span style='color:%1'>\u25CF</span>&nbsp; Pr\u00eat \u2014 Base de donn\u00e9es SQLite connect\u00e9e.").arg(Theme::vert())
                        : QStringLiteral("<span style='color:%1'>\u25CF</span>&nbsp; Base de donn\u00e9es indisponible.").arg(Theme::rouge()));
}

void MainWindow::creerBarreOutils()
{
    QToolBar* barre = addToolBar(QStringLiteral("Actions rapides"));
    barre->setMovable(false);
    barre->setFloatable(false);

    QPushButton* bT = creerBouton(QStringLiteral("+ Nouvelle Transaction"), QStringLiteral("primaire"));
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

    m_boutonTheme = creerBouton(m_sombre ? QStringLiteral("\u2600 Mode Clair") : QStringLiteral("\u263E Mode Sombre"));
    m_boutonTheme->setObjectName(QStringLiteral("boutonTheme"));
    connect(m_boutonTheme, SIGNAL(clicked()), this, SLOT(basculerTheme()));
    barre->addWidget(m_boutonTheme);
    barre->addWidget(new QLabel(QStringLiteral("   P\u00e9riode :  ")));
    m_comboMois = new QComboBox;
    for (int m = 1; m <= 12; ++m) m_comboMois->addItem(nomMois(m), m);
    m_comboAnnee = new QComboBox;
    const int courante = QDate::currentDate().year();
    for (int a = courante - 5; a <= courante + 2; ++a) m_comboAnnee->addItem(QString::number(a), a);
    m_comboMois->setCurrentIndex(QDate::currentDate().month() - 1);
    m_comboAnnee->setCurrentIndex(m_comboAnnee->findData(courante));
    barre->addWidget(m_comboMois);
    barre->addWidget(m_comboAnnee);

    QLabel* base = new QLabel(QStringLiteral("   SQLite : cashfl00d.db"));
    base->setObjectName(QStringLiteral("etiquetteBase"));
    barre->addWidget(base);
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
        QListWidgetItem* it = new QListWidgetItem(m_listeComptes);
        it->setFlags(Qt::ItemIsEnabled);
        it->setSizeHint(QSize(0, 62));
        m_listeComptes->setItemWidget(it, creerCarteCompte(c, solde));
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

void MainWindow::afficherMessage(const QString& texte)
{
    m_etat->setText(QStringLiteral("<span style='color:%1'>\u25CF</span>&nbsp; ").arg(Theme::vert()) + texte.toHtmlEscaped());
    m_minuterie->start(5000);
}

void MainWindow::afficherErreur(const QString& texte)
{
    m_etat->setText(QStringLiteral("<span style='color:%1'>\u26A0</span>&nbsp; ").arg(Theme::rouge()) + texte.toHtmlEscaped());
    m_minuterie->start(8000);
}

void MainWindow::afficherManuel()
{
    QMessageBox::information(this, QStringLiteral("Manuel d'utilisation"), QStringLiteral(
        "<b>Prise en main</b><br>"
        "1. Cr\u00e9ez un compte (<i>+ Compte</i>) puis vos cat\u00e9gories et plafonds (<i>+ Budget / Cat\u00e9gorie</i>).<br>"
        "2. Saisissez vos op\u00e9rations avec <i>+ Nouvelle Transaction</i>.<br>"
        "3. Choisissez le mois et l'ann\u00e9e en haut \u00e0 droite : toutes les pages suivent cette p\u00e9riode.<br><br>"
        "<b>Les pages</b><br>"
        "\u2022 <i>Tableau de bord</i> : soldes, revenus, d\u00e9penses, plafonds et 5 derni\u00e8res op\u00e9rations.<br>"
        "\u2022 <i>Transactions</i> : recherche et filtres en temps r\u00e9el, modification et suppression.<br>"
        "\u2022 <i>Comptes</i> : r\u00e9organisation avec \u2191 \u2193, \u00e9dition et suppression.<br>"
        "\u2022 <i>Budgets &amp; Cat\u00e9gories</i> : barre verte (&lt; 85 %), orange (85-100 %), rouge (&gt; 100 %).<br>"
        "\u2022 <i>R\u00e9currences</i> : op\u00e9rations p\u00e9riodiques ; <i>Ex\u00e9cuter maintenant</i> g\u00e9n\u00e8re les \u00e9ch\u00e9ances dues.<br>"
        "\u2022 <i>Donn\u00e9es &amp; Outils</i> : sauvegarde, restauration, donn\u00e9es de d\u00e9monstration, r\u00e9initialisation."));
}

void MainWindow::afficherAPropos()
{
    QMessageBox::about(this, QStringLiteral("\u00c0 propos de Ca$hfl00d"), QStringLiteral(
        "<b>Ca$hfl00d</b> \u2014 gestion financi\u00e8re personnelle<br>"
        "Version 1.0 \u2022 Groupe_18<br>"
        "IFRI, Universit\u00e9 d'Abomey-Calavi \u2014 \u00c9preuve pratique Qt / C++ 2026-2027<br>"
        "C++ \u2022 Qt %1 \u2022 SQLite").arg(QString::fromLatin1(qVersion())));
}

// ---- theme clair / sombre et couleur d'accentuation --------------------------

void MainWindow::appliquerTheme(bool avecMessage)
{
    setStyleSheet(Theme::feuilleDeStyle(m_sombre, m_accent));
    Theme::enregistrer(m_sombre, m_accent);
    if (m_boutonTheme)
        m_boutonTheme->setText(m_sombre ? QStringLiteral("\u2600 Mode Clair") : QStringLiteral("\u263E Mode Sombre"));
    if (m_actionClair) m_actionClair->setChecked(!m_sombre);
    if (m_actionSombre) m_actionSombre->setChecked(m_sombre);
    rafraichirTout();                           // reconstruit les pastilles, cartes et couleurs "en ligne"
    restaurerEtat();
    if (avecMessage)
        afficherMessage(m_sombre ? QStringLiteral("Th\u00e8me sombre appliqu\u00e9.") : QStringLiteral("Th\u00e8me clair appliqu\u00e9."));
}

void MainWindow::definirTheme(bool sombre)
{
    if (sombre == m_sombre) return;
    m_sombre = sombre;
    appliquerTheme(true);
}

void MainWindow::definirAccent(const QString& couleur)
{
    m_accent = QColor(couleur).isValid() ? QColor(couleur).name() : QString();
    appliquerTheme(false);
    afficherMessage(m_accent.isEmpty() ? QStringLiteral("Couleur d'accentuation par d\u00e9faut r\u00e9tablie.")
                                       : QStringLiteral("Couleur d'accentuation modifi\u00e9e."));
}

void MainWindow::basculerTheme()
{
    definirTheme(!m_sombre);
}

void MainWindow::choisirAccent()
{
    const QColor actuelle(m_accent.isEmpty() ? Theme::accentParDefaut() : m_accent);
    const QColor choisie = QColorDialog::getColor(actuelle, this, QStringLiteral("Couleur d'accentuation"));
    if (choisie.isValid()) definirAccent(choisie.name());
}
