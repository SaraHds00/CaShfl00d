#include "pages.h"

#include "actions.h"
#include "demoprototype.h"
#include "ImportExportService.h"
#include "format.h"
#include "theme.h"
#include "ui_helpers.h"

#include <QColorDialog>
#include <QDate>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMap>
#include <QMessageBox>
#include <QProgressBar>
#include <QScrollArea>
#include <QTableWidget>
#include <QVBoxLayout>

// ============================================================================
//  Page 4 : budgets et categories
// ============================================================================
PageBudgets::PageBudgets(FinanceController* c, QWidget* parent) : PageBase(c, parent)
{
    QVBoxLayout* principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 20, 24, 20);
    principal->setSpacing(12);

    QHBoxLayout* entete = new QHBoxLayout;
    QVBoxLayout* titres = new QVBoxLayout;
    QLabel* titre = new QLabel(QStringLiteral("Budgets & cat\u00e9gories"), this);
    titre->setObjectName(QStringLiteral("titrePage"));
    m_sousTitre = new QLabel(this);
    m_sousTitre->setObjectName(QStringLiteral("sousTitre"));
    titres->addWidget(titre);
    titres->addWidget(m_sousTitre);
    entete->addLayout(titres);
    entete->addStretch(1);
    QPushButton* nouvelle = creerBouton(QStringLiteral("+ Budget / Cat\u00e9gorie"), QStringLiteral("primaire"), this);
    connect(nouvelle, SIGNAL(clicked()), this, SLOT(nouvelleCategorie()));
    entete->addWidget(nouvelle);
    principal->addLayout(entete);

    QScrollArea* zone = new QScrollArea(this);
    zone->setWidgetResizable(true);
    zone->setFrameShape(QFrame::NoFrame);
    QWidget* contenu = new QWidget;
    QVBoxLayout* colonne = new QVBoxLayout(contenu);
    colonne->setContentsMargins(0, 0, 0, 0);
    m_liste = new QVBoxLayout;
    m_liste->setSpacing(10);
    colonne->addLayout(m_liste);
    colonne->addStretch(1);
    zone->setWidget(contenu);
    principal->addWidget(zone, 1);
}

void PageBudgets::nouvelleCategorie()
{
    if (Actions::ajouterCategorie(m_ctrl, this)) emit message(QStringLiteral("Cat\u00e9gorie enregistr\u00e9e."));
}

void PageBudgets::rafraichir(int annee, int mois)
{
    m_sousTitre->setText(QStringLiteral("Consommation de %1 %2").arg(nomMois(mois)).arg(annee));
    viderLayout(m_liste);

    QMap<int, EtatBudget> etats;
    for (const EtatBudget& e : m_ctrl->calculerEtatsBudgetsMois(annee, mois)) etats.insert(e.categorieId, e);

    for (const CategorieBudget& cat : m_ctrl->getCategories()) {
        const EtatBudget e = etats.value(cat.id);

        QFrame* carte = creerCarte();
        QVBoxLayout* l = new QVBoxLayout(carte);
        l->setContentsMargins(16, 12, 16, 12);
        l->setSpacing(6);

        QHBoxLayout* haut = new QHBoxLayout;
        QLabel* pastille = new QLabel;
        pastille->setFixedSize(14, 14);
        pastille->setStyleSheet(QStringLiteral("background:%1; border-radius:7px;").arg(cat.codeCouleur));
        QLabel* nom = new QLabel(QStringLiteral("<b>%1</b>").arg(cat.nom.toHtmlEscaped()));
        haut->addWidget(pastille);
        haut->addWidget(nom);
        haut->addStretch(1);

        QString etat;
        if (cat.plafondMensuel > 0.0) {
            etat = QStringLiteral("%1 sur %2  (%3 %)")
                       .arg(formatMontant(e.depensesMois, false), formatMontant(cat.plafondMensuel))
                       .arg(qRound(e.tauxConsommation));
        } else {
            etat = QStringLiteral("D\u00e9pens\u00e9 : %1  \u00b7  pas de plafond").arg(formatMontant(e.depensesMois));
        }
        QLabel* texte = new QLabel(etat);
        if (e.statut == QLatin1String("depasse")) { texte->setStyleSheet(QStringLiteral("font-weight:bold;")); definirTon(texte, "negatif"); }
        else if (e.statut == QLatin1String("alerte")) { texte->setStyleSheet(QStringLiteral("font-weight:bold;")); definirTon(texte, "alerte"); }
        haut->addWidget(texte);
        l->addLayout(haut);

        if (cat.plafondMensuel > 0.0) {
            QProgressBar* barre = new QProgressBar;
            barre->setRange(0, 100);
            barre->setValue(qMin(100, qRound(e.tauxConsommation)));
            barre->setTextVisible(false);
            barre->setFixedHeight(10);
            barre->setStyleSheet(styleBarre(e.statut));
            l->addWidget(barre);
        }

        QHBoxLayout* boutons = new QHBoxLayout;
        boutons->addStretch(1);
        QPushButton* modifier = creerBouton(QStringLiteral("Modifier"), QStringLiteral("petit"));
        QPushButton* supprimer = creerBouton(QStringLiteral("Supprimer"), QStringLiteral("danger"));
        supprimer->setStyleSheet(QStringLiteral("padding:3px 8px;"));
        boutons->addWidget(modifier);
        boutons->addWidget(supprimer);
        l->addLayout(boutons);
        m_liste->addWidget(carte);

        connect(modifier, &QPushButton::clicked, this, [this, cat]() {
            if (Actions::modifierCategorie(m_ctrl, this, cat)) emit message(QStringLiteral("Cat\u00e9gorie modifi\u00e9e."));
        });
        connect(supprimer, &QPushButton::clicked, this, [this, cat]() {
            if (Actions::supprimerCategorie(m_ctrl, this, cat)) emit message(QStringLiteral("Cat\u00e9gorie supprim\u00e9e."));
        });
    }
}

// ============================================================================
//  Page 5 : recurrences et echeances
// ============================================================================
PageRecurrences::PageRecurrences(FinanceController* c, QWidget* parent) : PageBase(c, parent)
{
    QVBoxLayout* principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 20, 24, 20);
    principal->setSpacing(12);

    QHBoxLayout* entete = new QHBoxLayout;
    QLabel* titre = new QLabel(QStringLiteral("R\u00e9currences & \u00e9ch\u00e9ances"), this);
    titre->setObjectName(QStringLiteral("titrePage"));
    entete->addWidget(titre);
    entete->addStretch(1);
    QPushButton* executer = creerBouton(QStringLiteral("Ex\u00e9cuter maintenant"), QString(), this);
    connect(executer, SIGNAL(clicked()), this, SLOT(executerMaintenant()));
    QPushButton* nouvelle = creerBouton(QStringLiteral("+ Nouvelle r\u00e9currence"), QStringLiteral("primaire"), this);
    connect(nouvelle, SIGNAL(clicked()), this, SLOT(nouvelleRecurrence()));
    entete->addWidget(executer);
    entete->addWidget(nouvelle);
    principal->addLayout(entete);

    m_table = new QTableWidget(0, 7, this);
    m_table->setHorizontalHeaderLabels({ QStringLiteral("Libell\u00e9"), QStringLiteral("Montant"),
                                         QStringLiteral("Fr\u00e9quence"), QStringLiteral("Compte"),
                                         QStringLiteral("\u00c9ch\u00e9ance"), QStringLiteral("\u00c9tat"),
                                         QStringLiteral("Actions") });
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(40);
    QHeaderView* h = m_table->horizontalHeader();
    h->setSectionResizeMode(0, QHeaderView::Stretch);                  // le libelle prend la place restante
    for (int col = 1; col < 7; ++col) h->setSectionResizeMode(col, QHeaderView::ResizeToContents);
    principal->addWidget(m_table, 1);
}

void PageRecurrences::nouvelleRecurrence()
{
    if (Actions::ajouterRecurrence(m_ctrl, this)) emit message(QStringLiteral("R\u00e9currence enregistr\u00e9e."));
}

void PageRecurrences::executerMaintenant()
{
    const int n = m_ctrl->traiterEcheancesDues(QDate::currentDate());
    if (n < 0)       QMessageBox::warning(this, QStringLiteral("\u00c9ch\u00e9ances"), m_ctrl->derniereErreur());
    else if (n == 0) emit message(QStringLiteral("Aucune \u00e9ch\u00e9ance due."));
    else             emit message(QStringLiteral("%1 transaction(s) g\u00e9n\u00e9r\u00e9e(s) par les \u00e9ch\u00e9ances.").arg(n));
}

void PageRecurrences::rafraichir(int, int)
{
    QMap<int, QString> nomsComptes;
    for (const Compte& c : m_ctrl->getComptes()) nomsComptes.insert(c.id, c.nom);

    const QVector<TransactionRecurrente> liste = m_ctrl->getTransactionsRecurrentes();
    m_table->setRowCount(liste.size());
    const QDate aujourdhui = QDate::currentDate();

    for (int r = 0; r < liste.size(); ++r) {
        const TransactionRecurrente& rec = liste.at(r);
        const bool revenu = rec.type == TypeTransaction::Revenu;
        QString frequence;
        switch (rec.frequence) {
        case FrequenceRecurrence::Hebdomadaire: frequence = QStringLiteral("Hebdomadaire"); break;
        case FrequenceRecurrence::Mensuelle:    frequence = QStringLiteral("Mensuelle"); break;
        case FrequenceRecurrence::Annuelle:     frequence = QStringLiteral("Annuelle"); break;
        }

        // Badge d'echeance : due / proche (7 jours) / planifiee / inactive.
        const int jours = aujourdhui.daysTo(rec.prochaineEcheance);
        QString etat;
        QColor couleur;
        if (!rec.active)      { etat = QStringLiteral("Inactive");        couleur = QColor(Theme::gris()); }
        else if (jours <= 0)  { etat = QStringLiteral("\u00c9chue");      couleur = QColor(Theme::rouge()); }
        else if (jours <= 7)  { etat = QStringLiteral("Dans %1 j").arg(jours); couleur = QColor(Theme::orange()); }
        else                  { etat = QStringLiteral("Planifi\u00e9e");  couleur = QColor(Theme::vert()); }

        auto itemAligne = [](const QString& t, Qt::Alignment a) {
            QTableWidgetItem* it = new QTableWidgetItem(t);
            it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
            it->setTextAlignment(a);
            return it;
        };
        auto item = [&itemAligne](const QString& t) { return itemAligne(t, Qt::AlignLeft | Qt::AlignVCenter); };
        m_table->setItem(r, 0, item(rec.libelle));
        QTableWidgetItem* montant = itemAligne((revenu ? QStringLiteral("+ ") : QStringLiteral("\u2212 ")) + formatMontant(rec.montant),
                                         Qt::AlignRight | Qt::AlignVCenter);
        montant->setForeground(revenu ? QColor(Theme::vert()) : QColor(Theme::rouge()));
        m_table->setItem(r, 1, montant);
        m_table->setItem(r, 2, item(frequence));
        m_table->setItem(r, 3, item(nomsComptes.value(rec.compteId)));
        m_table->setItem(r, 4, item(rec.prochaineEcheance.toString(QStringLiteral("dd/MM/yyyy"))));
        QTableWidgetItem* badge = item(etat);
        badge->setForeground(couleur);
        QFont f = badge->font();
        f.setBold(true);
        badge->setFont(f);
        m_table->setItem(r, 5, badge);

        QWidget* cellule = new QWidget;
        QHBoxLayout* l = new QHBoxLayout(cellule);
        l->setContentsMargins(4, 2, 4, 2);
        l->setSpacing(6);
        QPushButton* modifier = creerBouton(QStringLiteral("Modifier"), QStringLiteral("petit"), cellule);
        QPushButton* pause = creerBouton(rec.active ? QStringLiteral("Pause") : QStringLiteral("Activer"),
                                         QStringLiteral("petit"), cellule);
        QPushButton* supprimer = creerBouton(QStringLiteral("Supprimer"), QStringLiteral("danger"), cellule);
        supprimer->setStyleSheet(QStringLiteral("padding:3px 8px;"));
        l->addWidget(modifier);
        l->addWidget(pause);
        l->addWidget(supprimer);
        m_table->setCellWidget(r, 6, cellule);

        connect(modifier, &QPushButton::clicked, this, [this, rec]() {
            if (Actions::modifierRecurrence(m_ctrl, this, rec)) emit message(QStringLiteral("R\u00e9currence modifi\u00e9e."));
        });
        connect(pause, &QPushButton::clicked, this, [this, rec]() {
            if (m_ctrl->activerTransactionRecurrente(rec.id, !rec.active)) {
                emit message(rec.active ? QStringLiteral("R\u00e9currence mise en pause.") : QStringLiteral("R\u00e9currence r\u00e9activ\u00e9e."));
            }
        });
        connect(supprimer, &QPushButton::clicked, this, [this, rec]() {
            if (Actions::supprimerRecurrence(m_ctrl, this, rec)) emit message(QStringLiteral("R\u00e9currence supprim\u00e9e."));
        });
    }
}

// ============================================================================
//  Page 6 : donnees, sauvegarde et outils
// ============================================================================
PageDonnees::PageDonnees(FinanceController* c, QWidget* parent) : PageBase(c, parent), m_annee(QDate::currentDate().year())
{
    QVBoxLayout* principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 20, 24, 20);
    principal->setSpacing(10);

    QLabel* titre = new QLabel(QStringLiteral("Donn\u00e9es & outils"), this);
    titre->setObjectName(QStringLiteral("titrePage"));
    principal->addWidget(titre);

    // --- import / export : CSV, JSON, XML ---
    QGroupBox* gi = new QGroupBox(QStringLiteral("Import / Export"), this);
    QHBoxLayout* li = new QHBoxLayout(gi);
    QLabel* ti = new QLabel(QStringLiteral("\u00c9changez vos transactions avec un tableur ou une autre application (doublons ignor\u00e9s, import tout ou rien)."), gi);
    ti->setObjectName(QStringLiteral("sousTitre"));
    ti->setWordWrap(true);
    QPushButton* bCsv = creerBouton(QStringLiteral("Exporter CSV"), QString(), gi);
    QPushButton* bJson = creerBouton(QStringLiteral("Exporter JSON"), QString(), gi);
    QPushButton* bXml = creerBouton(QStringLiteral("Exporter XML"), QString(), gi);
    QPushButton* bImport = creerBouton(QStringLiteral("Importer\u2026"), QStringLiteral("primaire"), gi);
    li->addWidget(ti, 1);
    li->addWidget(bCsv);
    li->addWidget(bJson);
    li->addWidget(bXml);
    li->addWidget(bImport);
    connect(bCsv, SIGNAL(clicked()), this, SLOT(exporterCsv()));
    connect(bJson, SIGNAL(clicked()), this, SLOT(exporterJson()));
    connect(bXml, SIGNAL(clicked()), this, SLOT(exporterXml()));
    connect(bImport, SIGNAL(clicked()), this, SLOT(importer()));
    principal->addWidget(gi);

    // --- apparence : theme clair / sombre et couleur d'accentuation ---
    QGroupBox* ga = new QGroupBox(QStringLiteral("Apparence"), this);
    QHBoxLayout* la = new QHBoxLayout(ga);
    QLabel* ta = new QLabel(QStringLiteral("Th\u00e8me et couleur principale, m\u00e9moris\u00e9s pour le prochain lancement."), ga);
    ta->setObjectName(QStringLiteral("sousTitre"));
    QPushButton* bClair = creerBouton(QStringLiteral("Th\u00e8me clair"), QString(), ga);
    QPushButton* bSombre = creerBouton(QStringLiteral("Th\u00e8me sombre"), QString(), ga);
    QPushButton* bAccent = creerBouton(QStringLiteral("Couleur d'accentuation\u2026"), QString(), ga);
    QPushButton* bDefaut = creerBouton(QStringLiteral("Couleur par d\u00e9faut"), QString(), ga);
    la->addWidget(ta, 1);
    la->addWidget(bClair);
    la->addWidget(bSombre);
    la->addWidget(bAccent);
    la->addWidget(bDefaut);
    connect(bClair, &QPushButton::clicked, this, [this]() { emit themeDemande(false); });
    connect(bSombre, &QPushButton::clicked, this, [this]() { emit themeDemande(true); });
    connect(bAccent, SIGNAL(clicked()), this, SLOT(choisirAccent()));
    connect(bDefaut, &QPushButton::clicked, this, [this]() { emit accentDemande(QString()); });
    principal->addWidget(ga);

    // --- sauvegarde ---
    QGroupBox* gs = new QGroupBox(QStringLiteral("Sauvegarde"), this);
    QHBoxLayout* ls = new QHBoxLayout(gs);
    QLabel* ts = new QLabel(QStringLiteral("Copiez la base dans un fichier, ou restaurez une sauvegarde pr\u00e9c\u00e9dente."), gs);
    ts->setObjectName(QStringLiteral("sousTitre"));
    QPushButton* bSauv = creerBouton(QStringLiteral("Sauvegarder\u2026"), QString(), gs);
    QPushButton* bRest = creerBouton(QStringLiteral("Restaurer\u2026"), QString(), gs);
    ls->addWidget(ts, 1);
    ls->addWidget(bSauv);
    ls->addWidget(bRest);
    connect(bSauv, SIGNAL(clicked()), this, SLOT(sauvegarder()));
    connect(bRest, SIGNAL(clicked()), this, SLOT(restaurer()));
    principal->addWidget(gs);

    // --- demonstration ---
    QGroupBox* gd = new QGroupBox(QStringLiteral("Donn\u00e9es de d\u00e9monstration"), this);
    QHBoxLayout* ld = new QHBoxLayout(gd);
    QLabel* td = new QLabel(QStringLiteral("Sur une base vide : \u00ab Charger la d\u00e9mo \u00bb ajoute une ann\u00e9e d'op\u00e9rations ; \u00ab Exemple du prototype \u00bb reproduit l'\u00e9cran du prototype (novembre 2026)."), gd);
    td->setObjectName(QStringLiteral("sousTitre"));
    td->setWordWrap(true);
    QPushButton* bDemo = creerBouton(QStringLiteral("Charger la d\u00e9mo"), QString(), gd);
    QPushButton* bProto = creerBouton(QStringLiteral("Exemple du prototype"), QString(), gd);
    ld->addWidget(td, 1);
    ld->addWidget(bDemo);
    ld->addWidget(bProto);
    connect(bDemo, SIGNAL(clicked()), this, SLOT(chargerDemo()));
    connect(bProto, SIGNAL(clicked()), this, SLOT(chargerPrototype()));
    principal->addWidget(gd);

    // --- zone dangereuse ---
    QGroupBox* gr = new QGroupBox(QStringLiteral("Zone dangereuse"), this);
    QHBoxLayout* lr = new QHBoxLayout(gr);
    QLabel* tr = new QLabel(QStringLiteral("Supprime d\u00e9finitivement comptes, transactions, budgets et r\u00e9currences."), gr);
    tr->setObjectName(QStringLiteral("sousTitre"));
    QPushButton* bReset = creerBouton(QStringLiteral("R\u00e9initialiser toutes les donn\u00e9es"), QStringLiteral("danger"), gr);
    lr->addWidget(tr, 1);
    lr->addWidget(bReset);
    connect(bReset, SIGNAL(clicked()), this, SLOT(reinitialiser()));
    principal->addWidget(gr);

    principal->addStretch(1);
}

void PageDonnees::rafraichir(int annee, int)
{
    m_annee = annee;
}

void PageDonnees::sauvegarder()
{
    const QString defaut = QStringLiteral("cashfl00d-sauvegarde-%1.db").arg(QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd")));
    const QString chemin = QFileDialog::getSaveFileName(this, QStringLiteral("Sauvegarder la base"), defaut,
                                                        QStringLiteral("Base de donn\u00e9es (*.db)"));
    if (chemin.isEmpty()) return;
    if (m_ctrl->sauvegarderBase(chemin)) emit message(QStringLiteral("Sauvegarde enregistr\u00e9e."));
    else QMessageBox::warning(this, QStringLiteral("Sauvegarde"), m_ctrl->derniereErreur());
}

void PageDonnees::restaurer()
{
    const QString chemin = QFileDialog::getOpenFileName(this, QStringLiteral("Restaurer une sauvegarde"), QString(),
                                                        QStringLiteral("Base de donn\u00e9es (*.db)"));
    if (chemin.isEmpty()) return;
    const QMessageBox::StandardButton rep = QMessageBox::warning(
        this, QStringLiteral("Restaurer"),
        QStringLiteral("Les donn\u00e9es actuelles seront remplac\u00e9es par celles de la sauvegarde. Continuer ?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (rep != QMessageBox::Yes) return;
    if (m_ctrl->restaurerBase(chemin)) emit message(QStringLiteral("Sauvegarde restaur\u00e9e."));
    else QMessageBox::warning(this, QStringLiteral("Restauration"), m_ctrl->derniereErreur());
}

void PageDonnees::chargerDemo()
{
    if (!m_ctrl->getComptes().isEmpty()) {
        QMessageBox::information(this, QStringLiteral("D\u00e9monstration"),
                                 QStringLiteral("La d\u00e9monstration s'ajoute \u00e0 une base vide.\n"
                                                "R\u00e9initialisez d'abord les donn\u00e9es si vous le souhaitez."));
        return;
    }
    if (m_ctrl->chargerDonneesDemo(m_annee)) emit message(QStringLiteral("Donn\u00e9es de d\u00e9monstration charg\u00e9es."));
    else QMessageBox::warning(this, QStringLiteral("D\u00e9monstration"), m_ctrl->derniereErreur());
}

void PageDonnees::exporterCsv() { exporterVers(static_cast<int>(ImportExportService::Format::Csv)); }
void PageDonnees::exporterJson() { exporterVers(static_cast<int>(ImportExportService::Format::Json)); }
void PageDonnees::exporterXml() { exporterVers(static_cast<int>(ImportExportService::Format::Xml)); }

void PageDonnees::exporterVers(int numeroFormat)
{
    const ImportExportService::Format format = static_cast<ImportExportService::Format>(numeroFormat);
    const QString nom = ImportExportService::nomFormat(format);
    const QString defaut = QStringLiteral("cashfl00d-export-%1.%2")
                               .arg(QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd")), ImportExportService::extension(format));
    QString chemin = QFileDialog::getSaveFileName(this, QStringLiteral("Exporter en %1").arg(nom), defaut,
                                                  QStringLiteral("Fichier %1 (*.%2)").arg(nom, ImportExportService::extension(format)));
    if (chemin.isEmpty()) return;
    if (!chemin.endsWith(QLatin1Char('.') + ImportExportService::extension(format), Qt::CaseInsensitive))
        chemin += QLatin1Char('.') + ImportExportService::extension(format);
    QString erreur;
    ImportExportService service(m_ctrl);
    if (service.exporter(chemin, format, &erreur))
        emit message(QStringLiteral("Export %1 enregistr\u00e9 : %2").arg(nom, QFileInfo(chemin).fileName()));
    else
        QMessageBox::warning(this, QStringLiteral("Export"), erreur);
}

void PageDonnees::importer()
{
    const QString chemin = QFileDialog::getOpenFileName(
        this, QStringLiteral("Importer des transactions"), QString(),
        QStringLiteral("Fichiers Ca$hfl00d (*.csv *.json *.xml);;CSV (*.csv);;JSON (*.json);;XML (*.xml)"));
    if (chemin.isEmpty()) return;
    ImportExportService::Format format;
    if (!ImportExportService::formatDepuisChemin(chemin, &format)) {
        QMessageBox::warning(this, QStringLiteral("Import"),
                             QStringLiteral("Format non reconnu : utilisez un fichier .csv, .json ou .xml."));
        return;
    }
    const QMessageBox::StandardButton rep = QMessageBox::question(
        this, QStringLiteral("Importer"),
        QStringLiteral("Les donn\u00e9es du fichier \u00ab %1 \u00bb seront ajout\u00e9es \u00e0 la base actuelle "
                       "(les doublons sont ignor\u00e9s, les comptes et cat\u00e9gories inconnus sont cr\u00e9\u00e9s).\n\n"
                       "Pensez \u00e0 faire une sauvegarde avant. Continuer ?").arg(QFileInfo(chemin).fileName()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (rep != QMessageBox::Yes) return;

    ImportExportService service(m_ctrl);
    const ImportExportService::ResultatImport r = service.importer(chemin, format);
    if (r.succes) {
        QMessageBox::information(this, QStringLiteral("Import"), r.message);
        emit message(r.message);
        return;
    }
    QString detail = r.message;
    if (!r.erreurs.isEmpty()) {
        detail += QStringLiteral("\n\n") + r.erreurs.join(QLatin1Char('\n'));
        if (r.erreursTotal > r.erreurs.size())
            detail += QStringLiteral("\n\u2026 et %1 autre(s) erreur(s).").arg(r.erreursTotal - r.erreurs.size());
    }
    QMessageBox::warning(this, QStringLiteral("Import"), detail);
}

void PageDonnees::choisirAccent()
{
    const QColor choisie = QColorDialog::getColor(QColor(Theme::accentParDefaut()), this,
                                                  QStringLiteral("Couleur d'accentuation"));
    if (choisie.isValid()) emit accentDemande(choisie.name());
}

void PageDonnees::chargerPrototype()
{
    if (!m_ctrl->getComptes().isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Exemple du prototype"),
                                 QStringLiteral("L'exemple s'ajoute \u00e0 une base vide.\n"
                                                "R\u00e9initialisez d'abord les donn\u00e9es si vous le souhaitez."));
        return;
    }
    if (DemoPrototype::charger(m_ctrl))
        emit message(QStringLiteral("Exemple charg\u00e9 : s\u00e9lectionnez Novembre %1 dans la p\u00e9riode.").arg(DemoPrototype::annee()));
    else QMessageBox::warning(this, QStringLiteral("Exemple du prototype"), m_ctrl->derniereErreur());
}

void PageDonnees::reinitialiser()
{
    const QMessageBox::StandardButton rep = QMessageBox::warning(
        this, QStringLiteral("R\u00e9initialiser"),
        QStringLiteral("Toutes les donn\u00e9es seront d\u00e9finitivement supprim\u00e9es.\nCette action est irr\u00e9versible. Continuer ?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (rep != QMessageBox::Yes) return;
    if (m_ctrl->reinitialiserDonnees()) emit message(QStringLiteral("Donn\u00e9es r\u00e9initialis\u00e9es."));
    else QMessageBox::warning(this, QStringLiteral("R\u00e9initialisation"), m_ctrl->derniereErreur());
}
