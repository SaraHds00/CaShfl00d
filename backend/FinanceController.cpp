#include "FinanceController.h"

#include <QtGlobal>

// ============================================================================
//  Conversions entre les types du backend (Models.h) et ceux de la base
//  (Db::..., dbmodels.h). Tout est regroupe ici : si un format change, on ne
//  touche qu'a ce bloc.
// ============================================================================
namespace {

// Montants : le backend manipule des double, la base des entiers (1 FCFA).
qint64 versMontantDb(double montant) { return qRound64(montant); }

QString typeCompteVersTexte(TypeCompte t)
{
    switch (t) {
    case TypeCompte::MtnMobileMoney: return QStringLiteral("Mobile Money");
    case TypeCompte::Epargne:        return QStringLiteral("Epargne");
    case TypeCompte::Portefeuille:   return QStringLiteral("Portefeuille");
    case TypeCompte::Banque:         return QStringLiteral("Banque");
    case TypeCompte::Autre:          break;
    }
    return QStringLiteral("Autre");
}

TypeCompte typeCompteDepuisTexte(const QString& texte)
{
    if (texte.contains(QStringLiteral("mobile"), Qt::CaseInsensitive)) return TypeCompte::MtnMobileMoney;
    if (texte.contains(QStringLiteral("pargne"), Qt::CaseInsensitive)) return TypeCompte::Epargne;
    if (texte.contains(QStringLiteral("portefeuille"), Qt::CaseInsensitive)) return TypeCompte::Portefeuille;
    if (texte.contains(QStringLiteral("banque"), Qt::CaseInsensitive)) return TypeCompte::Banque;
    return TypeCompte::Autre;
}

QString typeOpVersTexte(TypeTransaction t)
{
    return t == TypeTransaction::Revenu ? Db::Ops::Revenu : Db::Ops::Depense;
}

TypeTransaction typeOpDepuisTexte(const QString& texte)
{
    return texte == Db::Ops::Revenu ? TypeTransaction::Revenu : TypeTransaction::Depense;
}

QString frequenceVersTexte(FrequenceRecurrence f)
{
    switch (f) {
    case FrequenceRecurrence::Hebdomadaire: return Db::Freq::Hebdomadaire;
    case FrequenceRecurrence::Mensuelle:    return Db::Freq::Mensuelle;
    case FrequenceRecurrence::Annuelle:     return Db::Freq::Annuelle;
    }
    return Db::Freq::Mensuelle;
}

FrequenceRecurrence frequenceDepuisTexte(const QString& texte)
{
    if (texte == Db::Freq::Hebdomadaire) return FrequenceRecurrence::Hebdomadaire;
    if (texte == Db::Freq::Annuelle)     return FrequenceRecurrence::Annuelle;
    return FrequenceRecurrence::Mensuelle;
}

Db::Compte versDb(const Compte& c)
{
    Db::Compte r;
    r.id = c.id;
    r.nom = c.nom;
    r.type = typeCompteVersTexte(c.type);
    r.soldeInitial = versMontantDb(c.soldeInitial);
    r.ordreAffichage = c.ordreAffichage;
    return r;
}

Compte depuisDb(const Db::Compte& c)
{
    Compte r;
    r.id = c.id;
    r.nom = c.nom;
    r.type = typeCompteDepuisTexte(c.type);
    r.soldeInitial = double(c.soldeInitial);
    r.ordreAffichage = c.ordreAffichage;
    return r;
}

Db::Categorie versDb(const CategorieBudget& c)
{
    Db::Categorie r;
    r.id = c.id;
    r.nom = c.nom;
    r.codeCouleur = c.codeCouleur;
    r.plafondMensuel = versMontantDb(c.plafondMensuel);
    return r;
}

CategorieBudget depuisDb(const Db::Categorie& c)
{
    CategorieBudget r;
    r.id = c.id;
    r.nom = c.nom;
    r.codeCouleur = c.codeCouleur;
    r.plafondMensuel = double(c.plafondMensuel);
    return r;
}

Db::Transaction versDb(const Transaction& t)
{
    Db::Transaction r;
    r.id = t.id;
    r.compteId = t.compteId;
    r.categorieId = t.categorieId;
    r.type = typeOpVersTexte(t.type);
    r.montant = versMontantDb(t.montant);
    r.date = t.date;
    r.description = t.description;
    return r;
}

Transaction depuisDb(const Db::Transaction& t)
{
    Transaction r;
    r.id = t.id;
    r.compteId = t.compteId;
    r.categorieId = t.categorieId;
    r.type = typeOpDepuisTexte(t.type);
    r.montant = double(t.montant);
    r.date = t.date;
    r.description = t.description;
    r.recurrenceId = t.recurrenceId;
    r.compteNom = t.compteNom;
    r.categorieNom = t.categorieNom;
    r.categorieCouleur = t.categorieCouleur;
    return r;
}

Db::TransactionRecurrente versDb(const TransactionRecurrente& t)
{
    Db::TransactionRecurrente r;
    r.id = t.id;
    r.libelle = t.libelle;
    r.compteId = t.compteId;
    r.categorieId = t.categorieId;
    r.type = typeOpVersTexte(t.type);
    r.montant = versMontantDb(t.montant);
    r.frequence = frequenceVersTexte(t.frequence);
    r.prochaineEcheance = t.prochaineEcheance;
    r.active = t.active;
    return r;
}

TransactionRecurrente depuisDb(const Db::TransactionRecurrente& t)
{
    TransactionRecurrente r;
    r.id = t.id;
    r.libelle = t.libelle;
    r.compteId = t.compteId;
    r.categorieId = t.categorieId;
    r.type = typeOpDepuisTexte(t.type);
    r.montant = double(t.montant);
    r.frequence = frequenceDepuisTexte(t.frequence);
    r.prochaineEcheance = t.prochaineEcheance;
    r.active = t.active;
    return r;
}

BilanPeriode versBilan(const Db::BilanMensuel& b)
{
    BilanPeriode r;
    r.totalRevenus = double(b.revenus);
    r.totalDepenses = double(b.depenses);
    r.soldeNet = r.totalRevenus - r.totalDepenses;
    if (r.soldeNet > 0.0)      r.economies = r.soldeNet;
    else if (r.soldeNet < 0.0) r.deficit = -r.soldeNet;
    return r;
}

} // namespace

// ============================================================================
//  Construction
// ============================================================================
FinanceController::FinanceController(const QString& cheminBase, QObject* parent)
    : QObject(parent)
{
    m_pret = m_db.initialiserBase(cheminBase);
    if (!m_pret) {
        emit erreurSurvenue(m_db.derniereErreur());
    }
}

bool FinanceController::baseOuverte() const { return m_pret && m_db.estOuverte(); }

QString FinanceController::derniereErreur() const { return m_db.derniereErreur(); }

bool FinanceController::finir(bool succes)
{
    if (succes) {
        emit donneesActualisees();
    } else {
        emit erreurSurvenue(m_db.derniereErreur());
    }
    return succes;
}

// ============================================================================
//  Comptes
// ============================================================================
int FinanceController::ajouterCompte(const Compte& compte)
{
    const int id = m_db.ajouterCompte(versDb(compte));
    finir(id > 0);
    return id > 0 ? id : -1;
}

bool FinanceController::modifierCompte(const Compte& compte)
{
    return finir(m_db.modifierCompte(versDb(compte)));
}

bool FinanceController::supprimerCompte(int compteId)
{
    return finir(m_db.supprimerCompte(compteId));
}

int FinanceController::nombreTransactionsCompte(int compteId) const
{
    return m_db.nombreTransactionsCompte(compteId);
}

bool FinanceController::deplacerCompte(int compteId, bool versLeHaut)
{
    return finir(m_db.deplacerCompte(compteId, versLeHaut));
}

QVector<Compte> FinanceController::getComptes() const
{
    QVector<Compte> res;
    const QList<Db::Compte> liste = m_db.listerComptes();
    res.reserve(liste.size());
    for (const Db::Compte& c : liste) res.append(depuisDb(c));
    return res;
}

double FinanceController::calculerSoldeCompte(int compteId) const
{
    return double(m_db.soldeActuel(compteId));
}

double FinanceController::calculerSoldeTotal() const
{
    return double(m_db.patrimoineTotal());
}

// ============================================================================
//  Categories et budgets
// ============================================================================
int FinanceController::ajouterCategorie(const CategorieBudget& categorie)
{
    const int id = m_db.ajouterCategorie(versDb(categorie));
    finir(id > 0);
    return id > 0 ? id : -1;
}

bool FinanceController::modifierCategorie(const CategorieBudget& categorie)
{
    return finir(m_db.modifierCategorie(versDb(categorie)));
}

bool FinanceController::supprimerCategorie(int categorieId)
{
    return finir(m_db.supprimerCategorie(categorieId));
}

QVector<CategorieBudget> FinanceController::getCategories() const
{
    QVector<CategorieBudget> res;
    const QList<Db::Categorie> liste = m_db.listerCategories();
    res.reserve(liste.size());
    for (const Db::Categorie& c : liste) res.append(depuisDb(c));
    return res;
}

QVector<EtatBudget> FinanceController::calculerEtatsBudgetsMois(int annee, int mois) const
{
    QVector<EtatBudget> etats;
    const QList<Db::Categorie> categories = m_db.listerCategories();
    etats.reserve(categories.size());

    for (const Db::Categorie& cat : categories) {
        EtatBudget etat;
        etat.categorieId = cat.id;
        etat.nomCategorie = cat.nom;
        etat.plafondMensuel = double(cat.plafondMensuel);
        etat.depensesMois = double(m_db.depensesCategorieMois(cat.id, annee, mois));

        if (cat.plafondMensuel > 0) {
            etat.tauxConsommation = (etat.depensesMois / etat.plafondMensuel) * 100.0;
            if (etat.tauxConsommation > 100.0) {
                etat.statut = QStringLiteral("depasse");
            } else if (etat.tauxConsommation >= 85.0) {      // seuil de la feuille de route : 85 %
                etat.statut = QStringLiteral("alerte");
            } else {
                etat.statut = QStringLiteral("normal");
            }
        } else {
            etat.tauxConsommation = 0.0;
            etat.statut = QStringLiteral("normal");
        }
        etats.append(etat);
    }
    return etats;
}

// ============================================================================
//  Transactions
// ============================================================================
bool FinanceController::ajouterTransaction(const Transaction& transaction, QString* messageErreur)
{
    if (!transaction.estValide()) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("Transaction invalide : v\u00e9rifiez le compte, le montant et la date.");
        }
        return false;
    }
    const bool ok = m_db.ajouterTransaction(versDb(transaction)) > 0;
    if (!ok && messageErreur) *messageErreur = m_db.derniereErreur();
    return finir(ok);
}

bool FinanceController::modifierTransaction(const Transaction& transaction, QString* messageErreur)
{
    if (!transaction.estValide()) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("Transaction invalide : v\u00e9rifiez le compte, le montant et la date.");
        }
        return false;
    }
    const bool ok = m_db.modifierTransaction(versDb(transaction));
    if (!ok && messageErreur) *messageErreur = m_db.derniereErreur();
    return finir(ok);
}

bool FinanceController::supprimerTransaction(int transactionId)
{
    return finir(m_db.supprimerTransaction(transactionId));
}

QVector<Transaction> FinanceController::getTransactions() const
{
    return filtrerTransactions();
}

QVector<Transaction> FinanceController::filtrerTransactions(
    int compteId,
    int categorieId,
    bool filtrerType,
    TypeTransaction type,
    const QDate& dateDebut,
    const QDate& dateFin,
    const QString& texteRecherche) const
{
    Db::FiltreTransactions f;
    f.compteId = compteId >= 0 ? compteId : 0;                   // base : 0 = tous les comptes
    // Backend : -1 = toutes, 0 = "sans categorie".  Base : 0 = toutes, -1 = "sans categorie".
    f.categorieId = categorieId < 0 ? 0 : (categorieId == 0 ? -1 : categorieId);
    if (filtrerType) f.typeOp = typeOpVersTexte(type);
    f.dateDebut = dateDebut;
    f.dateFin = dateFin;
    f.motCle = texteRecherche;                                   // insensible a la casse et aux accents

    QVector<Transaction> res;
    const QList<Db::Transaction> liste = m_db.rechercherTransactions(f);
    res.reserve(liste.size());
    for (const Db::Transaction& t : liste) res.append(depuisDb(t));
    return res;
}

// ============================================================================
//  Bilans
// ============================================================================
BilanPeriode FinanceController::calculerBilanMois(int annee, int mois) const
{
    return versBilan(m_db.totauxPeriode(annee, mois));
}

BilanPeriode FinanceController::calculerBilanAnnee(int annee) const
{
    return versBilan(m_db.totauxPeriode(annee, 0));
}

BilanPeriode FinanceController::calculerBilanGlobal() const
{
    return versBilan(m_db.totauxPeriode(QDate(), QDate()));
}

QVector<BilanPeriode> FinanceController::calculerBilanAnnuelParMois(int annee) const
{
    QVector<BilanPeriode> res;
    const QVector<Db::BilanMensuel> mois = m_db.bilanAnnuel(annee);
    res.reserve(mois.size());
    for (const Db::BilanMensuel& b : mois) res.append(versBilan(b));
    return res;
}

// ============================================================================
//  Recurrences
// ============================================================================
bool FinanceController::ajouterTransactionRecurrente(const TransactionRecurrente& recurrence, QString* messageErreur)
{
    if (!recurrence.estValide()) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("R\u00e9currence invalide : v\u00e9rifiez le libell\u00e9, le compte, le montant et la date.");
        }
        return false;
    }
    const bool ok = m_db.ajouterRecurrence(versDb(recurrence)) > 0;
    if (!ok && messageErreur) *messageErreur = m_db.derniereErreur();
    return finir(ok);
}

bool FinanceController::modifierTransactionRecurrente(const TransactionRecurrente& recurrence, QString* messageErreur)
{
    if (!recurrence.estValide()) {
        if (messageErreur) {
            *messageErreur = QStringLiteral("R\u00e9currence invalide : v\u00e9rifiez le libell\u00e9, le compte, le montant et la date.");
        }
        return false;
    }
    const bool ok = m_db.modifierRecurrence(versDb(recurrence));
    if (!ok && messageErreur) *messageErreur = m_db.derniereErreur();
    return finir(ok);
}

bool FinanceController::supprimerTransactionRecurrente(int recurrenceId)
{
    return finir(m_db.supprimerRecurrence(recurrenceId));
}

bool FinanceController::activerTransactionRecurrente(int recurrenceId, bool active)
{
    const QList<Db::TransactionRecurrente> liste = m_db.listerRecurrences();
    for (Db::TransactionRecurrente r : liste) {
        if (r.id == recurrenceId) {
            r.active = active;
            return finir(m_db.modifierRecurrence(r));
        }
    }
    return false;
}

QVector<TransactionRecurrente> FinanceController::getTransactionsRecurrentes() const
{
    QVector<TransactionRecurrente> res;
    const QList<Db::TransactionRecurrente> liste = m_db.listerRecurrences();
    res.reserve(liste.size());
    for (const Db::TransactionRecurrente& r : liste) res.append(depuisDb(r));
    return res;
}

int FinanceController::traiterEcheancesDues(const QDate& dateReference)
{
    const int n = m_db.genererEcheancesDues(dateReference);
    if (n > 0) {
        emit donneesActualisees();
    } else if (n < 0) {
        emit erreurSurvenue(m_db.derniereErreur());
    }
    return n;
}

// ============================================================================
//  Repartition par categorie
// ============================================================================
QVector<RepartitionCategorie> FinanceController::calculerRepartitionDepenses(const QDate& dateDebut, const QDate& dateFin) const
{
    QVector<RepartitionCategorie> res;
    const QList<Db::RepartitionCategorie> liste = m_db.repartitionCategories(dateDebut, dateFin);

    qint64 total = 0;
    for (const Db::RepartitionCategorie& r : liste) total += r.total;

    res.reserve(liste.size());
    for (const Db::RepartitionCategorie& r : liste) {
        RepartitionCategorie rep;
        rep.categorieId = r.categorieId;
        rep.nomCategorie = r.nom;
        rep.codeCouleur = r.codeCouleur;
        rep.montantTotal = double(r.total);
        rep.pourcentage = total > 0 ? (double(r.total) / double(total)) * 100.0 : 0.0;
        res.append(rep);
    }
    return res;
}

// ============================================================================
//  Donnees / outils
// ============================================================================
bool FinanceController::reinitialiserDonnees()
{
    return finir(m_db.reinitialiserDonnees());
}

bool FinanceController::sauvegarderBase(const QString& cheminDestination)
{
    const bool ok = m_db.sauvegarderVers(cheminDestination);
    if (!ok) emit erreurSurvenue(m_db.derniereErreur());
    return ok;
}

bool FinanceController::restaurerBase(const QString& cheminSource)
{
    return finir(m_db.restaurerDepuis(cheminSource));
}

bool FinanceController::chargerDonneesDemo(int annee)
{
    return finir(m_db.chargerDonneesDemo(annee));
}

// ============================================================================
//  Import par lot (tout ou rien)
// ============================================================================
bool FinanceController::commencerLot() { return m_db.commencerTransaction(); }
bool FinanceController::validerLot() { return m_db.validerTransaction(); }
void FinanceController::annulerLot() { m_db.annulerTransaction(); }
