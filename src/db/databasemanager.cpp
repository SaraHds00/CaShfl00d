#include "databasemanager.h"

#include <algorithm>
#include <utility>

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>
#include <QSqlError>
#include <QStandardPaths>
#include <QUuid>
#include <QVariant>

namespace Db {

// ============================================================================
//  Outils internes
// ============================================================================
namespace {

const QString kMemoire = QStringLiteral(":memory:");

// Garde RAII : ouvre une transaction SQL (imbriquable) et l'annule
// automatiquement si on quitte la fonction sans avoir appele commit().
// => une erreur au milieu d'une operation multi-etapes ne laisse JAMAIS la
//    base dans un etat a moitie modifie.
class TxScope {
public:
    explicit TxScope(DatabaseManager &m) : m_m(m), m_ok(m.commencerTransaction()) {}
    ~TxScope() { if (m_ok && !m_fini) m_m.annulerTransaction(); }
    bool ouverte() const { return m_ok; }
    bool commit() { m_fini = true; return m_ok && m_m.validerTransaction(); }
private:
    DatabaseManager &m_m;
    bool m_ok;
    bool m_fini = false;
};

// Une QString "nulle" serait liee comme NULL et violerait NOT NULL : on force "".
QString texteNonNul(const QString &s)
{
    const QString t = s.trimmed();
    return t.isNull() ? QString(QLatin1String("")) : t;
}

QVariant nullSiZero(int id)
{
    return id > 0 ? QVariant(id) : QVariant();   // QVariant() => NULL en base
}

bool typeValide(const QString &t)  { return t == Ops::Revenu || t == Ops::Depense; }
bool freqValide(const QString &f)
{
    return f == Freq::Hebdomadaire || f == Freq::Mensuelle || f == Freq::Annuelle;
}

QString couleurSure(const QString &c)
{
    static const QRegularExpression re(QStringLiteral("^#[0-9A-Fa-f]{6}$"));
    return re.match(c).hasMatch() ? c : QStringLiteral("#888888");
}

// k-ieme occurrence a partir d'une date de base. On ancre sur la date de base
// (31 janv. -> 28 fevr. -> 31 mars) plutot que d'enchainer, pour ne pas deriver.
QDate occurrence(const QDate &base, const QString &freq, int k)
{
    if (freq == Freq::Hebdomadaire) return base.addDays(7 * k);
    if (freq == Freq::Mensuelle)    return base.addMonths(k);
    if (freq == Freq::Annuelle)     return base.addYears(k);
    return QDate();
}

const QString kSelectTransactions = QStringLiteral(
    "SELECT t.id, t.compte_id, COALESCE(t.categorie_id, 0), t.type_op, t.montant, "
    "       t.date_op, t.description, COALESCE(t.recurrence_id, 0), "
    "       c.nom, COALESCE(k.nom, ''), COALESCE(k.code_couleur, '#888888') "
    "FROM transactions t "
    "JOIN comptes c ON c.id = t.compte_id "
    "LEFT JOIN categories k ON k.id = t.categorie_id ");

} // namespace

// ============================================================================
//  Cycle de vie
// ============================================================================
DatabaseManager &DatabaseManager::instance()
{
    // Parent = QCoreApplication : l'objet est detruit proprement a la fermeture
    // de l'application (avant la destruction des plugins SQL).
    static DatabaseManager *inst = new DatabaseManager(QCoreApplication::instance());
    return *inst;
}

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager() { fermer(); }

bool DatabaseManager::estOuverte() const { return m_db.isValid() && m_db.isOpen(); }

void DatabaseManager::fermer()
{
    if (m_db.isValid()) {
        if (m_profondeurTx > 0) {
            m_db.rollback();
            m_profondeurTx = 0;
        }
        m_db.close();
    }
    m_db = QSqlDatabase();                       // libere la reference avant removeDatabase
    if (!m_nomConnexion.isEmpty()) {
        QSqlDatabase::removeDatabase(m_nomConnexion);
        m_nomConnexion.clear();
    }
}

bool DatabaseManager::initialiserBase(const QString &cheminFichier)
{
    fermer();

    QString chemin = cheminFichier;
    if (chemin.isEmpty()) {
        // NB : definir QCoreApplication::setApplicationName() dans main() pour
        // obtenir un dossier propre a l'application.
        QString dossier = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (dossier.isEmpty())
            dossier = QDir::homePath() + QStringLiteral("/.cashfl00d");
        if (!QDir().mkpath(dossier)) {
            signalerErreur(QStringLiteral("Initialisation"),
                           QStringLiteral("Impossible de cr\u00e9er le dossier de donn\u00e9es : ") + dossier);
            return false;
        }
        chemin = dossier + QStringLiteral("/cashfl00d.db");
    } else if (chemin != kMemoire) {
        QDir().mkpath(QFileInfo(chemin).absolutePath());
    }

    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        signalerErreur(QStringLiteral("Initialisation"),
                       QStringLiteral("Le pilote SQLite de Qt (QSQLITE) est introuvable. "
                                      "V\u00e9rifiez que le module Qt SQL et ses plugins sont install\u00e9s."));
        return false;
    }

    m_nomConnexion = QStringLiteral("cashfl00d_") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_nomConnexion);
    m_db.setDatabaseName(chemin);
    m_db.setConnectOptions(QStringLiteral("QSQLITE_BUSY_TIMEOUT=3000"));

    if (!m_db.open()) {
        const QString detail = m_db.lastError().text();
        fermer();
        signalerErreur(QStringLiteral("Ouverture de la base"), detail);
        return false;
    }
    m_chemin = chemin;

    // Les cles etrangeres sont DESACTIVEES par defaut dans SQLite : a activer a
    // chaque connexion, hors transaction.
    if (!executerSimple(QStringLiteral("PRAGMA foreign_keys = ON"))) { fermer(); return false; }
    {
        QSqlQuery q = requete();
        if (!q.exec(QStringLiteral("PRAGMA foreign_keys")) || !q.next() || q.value(0).toInt() != 1) {
            fermer();
            signalerErreur(QStringLiteral("Initialisation"),
                           QStringLiteral("Impossible d'activer les cl\u00e9s \u00e9trang\u00e8res."));
            return false;
        }
    }

    const int version = versionSchema();       // echoue (-1) si le fichier n'est pas une base SQLite
    if (version < 0) { fermer(); return false; }
    if (version > VERSION_SCHEMA) {
        fermer();
        signalerErreur(QStringLiteral("Initialisation"),
                       QStringLiteral("Cette base a \u00e9t\u00e9 cr\u00e9\u00e9e par une version plus r\u00e9cente de l'application."));
        return false;
    }

    TxScope tx(*this);
    if (!tx.ouverte() || !creerSchema() || !insererCategoriesParDefaut() || !tx.commit()) {
        const QString detail = m_derniereErreur;
        fermer();
        m_derniereErreur = detail;
        return false;
    }
    return true;
}

int DatabaseManager::versionSchema() const
{
    QSqlQuery q = requete();
    if (!q.exec(QStringLiteral("PRAGMA user_version")) || !q.next()) {
        signalerErreur(QStringLiteral("Lecture de la base"),
                       q.lastError().text().isEmpty() ? QStringLiteral("fichier invalide") : q.lastError().text());
        return -1;
    }
    return q.value(0).toInt();
}

bool DatabaseManager::creerSchema()
{
    const QStringList instructions = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS comptes ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " nom TEXT NOT NULL UNIQUE,"
            " type TEXT NOT NULL DEFAULT 'Portefeuille',"
            " solde_initial INTEGER NOT NULL DEFAULT 0,"
            " ordre_affichage INTEGER NOT NULL DEFAULT 0)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS categories ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " nom TEXT NOT NULL UNIQUE,"
            " code_couleur TEXT NOT NULL DEFAULT '#888888',"
            " plafond_mensuel INTEGER CHECK (plafond_mensuel IS NULL OR plafond_mensuel >= 0))"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS transactions_recurrentes ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " libelle TEXT NOT NULL,"
            " compte_id INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE,"
            " categorie_id INTEGER REFERENCES categories(id) ON DELETE SET NULL,"
            " type_op TEXT NOT NULL CHECK (type_op IN ('revenu','depense')),"
            " montant INTEGER NOT NULL CHECK (montant > 0),"
            " frequence TEXT NOT NULL CHECK (frequence IN ('hebdomadaire','mensuelle','annuelle')),"
            " prochaine_echeance TEXT NOT NULL,"
            " active INTEGER NOT NULL DEFAULT 1)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS transactions ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " compte_id INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE,"
            " categorie_id INTEGER REFERENCES categories(id) ON DELETE SET NULL,"
            " type_op TEXT NOT NULL CHECK (type_op IN ('revenu','depense')),"
            " montant INTEGER NOT NULL CHECK (montant > 0),"
            " date_op TEXT NOT NULL,"
            " description TEXT NOT NULL DEFAULT '',"
            " recurrence_id INTEGER REFERENCES transactions_recurrentes(id) ON DELETE SET NULL)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tx_date   ON transactions(date_op)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tx_compte ON transactions(compte_id)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tx_cat    ON transactions(categorie_id)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_rec_ech   ON transactions_recurrentes(prochaine_echeance)"),
    };
    for (const QString &sql : instructions)
        if (!executerSimple(sql)) return false;

    // Version du schema : prepare les futures migrations.
    return executerSimple(QStringLiteral("PRAGMA user_version = %1").arg(VERSION_SCHEMA));
}

bool DatabaseManager::insererCategoriesParDefaut()
{
    QSqlQuery q = requete();
    if (!q.exec(QStringLiteral("SELECT COUNT(*) FROM categories")) || !q.next()) {
        signalerErreur(QStringLiteral("Categories"), q.lastError().text());
        return false;
    }
    if (q.value(0).toInt() > 0) return true;

    static const struct { const char *nom; const char *couleur; } defauts[] = {
        {"Alimentation", "#E67E22"}, {"Transport", "#3498DB"}, {"Logement", "#9B59B6"},
        {"Sant\u00e9", "#E74C3C"},   {"Loisirs", "#1ABC9C"},   {"\u00c9ducation", "#F1C40F"},
        {"Factures", "#7F8C8D"},     {"Salaire", "#2ECC71"},    {"Autres", "#95A5A6"},
    };
    for (const auto &d : defauts) {
        Categorie c;
        c.nom = QString::fromUtf8(d.nom);
        c.codeCouleur = QString::fromLatin1(d.couleur);
        if (ajouterCategorie(c) < 0) return false;
    }
    return true;
}

// ============================================================================
//  Aides
// ============================================================================
QSqlQuery DatabaseManager::requete() const { return QSqlQuery(m_db); }

bool DatabaseManager::preparer(QSqlQuery &q, const QString &sql) const
{
    if (!q.prepare(sql)) {
        signalerErreur(QStringLiteral("Pr\u00e9paration de la requ\u00eate"), q.lastError().text());
        return false;
    }
    return true;
}

bool DatabaseManager::executer(QSqlQuery &q) const
{
    if (!q.exec()) {
        signalerErreur(QStringLiteral("Ex\u00e9cution de la requ\u00eate"), q.lastError().text());
        return false;
    }
    return true;
}

bool DatabaseManager::executerSimple(const QString &sql) const
{
    QSqlQuery q = requete();
    if (!q.exec(sql)) {
        signalerErreur(QStringLiteral("Ex\u00e9cution de la requ\u00eate"), q.lastError().text());
        return false;
    }
    return true;
}

QString DatabaseManager::traduireErreurSql(const QString &detail)
{
    if (detail.contains(QStringLiteral("UNIQUE constraint")))
        return QStringLiteral("Un \u00e9l\u00e9ment portant ce nom existe d\u00e9j\u00e0.");
    if (detail.contains(QStringLiteral("CHECK constraint")))
        return QStringLiteral("Valeur refus\u00e9e par la base (montant, type ou fr\u00e9quence invalide).");
    if (detail.contains(QStringLiteral("FOREIGN KEY constraint")))
        return QStringLiteral("R\u00e9f\u00e9rence invalide : compte ou cat\u00e9gorie inexistant.");
    return detail;
}

void DatabaseManager::signalerErreur(const QString &contexte, const QString &detail) const
{
    m_derniereErreur = contexte + QStringLiteral(" : ") + traduireErreurSql(detail);
    qWarning().noquote() << "[DatabaseManager]" << m_derniereErreur << "| detail brut:" << detail;
    // Les methodes de lecture sont const ; l'emission d'un signal ne modifie pas
    // l'etat logique de l'objet, d'ou ce const_cast volontaire.
    emit const_cast<DatabaseManager *>(this)->erreur(m_derniereErreur);
}

QString DatabaseManager::normaliser(const QString &texte)
{
    QString decompose = texte.normalized(QString::NormalizationForm_D);
    QString res;
    res.reserve(decompose.size());
    for (const QChar &c : decompose)
        if (c.category() != QChar::Mark_NonSpacing)    // retire les accents
            res.append(c);
    return res.toCaseFolded();
}

QString DatabaseManager::debutPeriode(int annee, int mois)
{
    return QDate(annee, mois > 0 ? mois : 1, 1).toString(Qt::ISODate);
}

QString DatabaseManager::finPeriode(int annee, int mois)
{
    const QDate debut(annee, mois > 0 ? mois : 1, 1);
    return (mois > 0 ? debut.addMonths(1) : debut.addYears(1)).toString(Qt::ISODate);
}

Transaction DatabaseManager::transactionDepuis(const QSqlQuery &q)
{
    Transaction t;
    t.id               = q.value(0).toInt();
    t.compteId         = q.value(1).toInt();
    t.categorieId      = q.value(2).toInt();
    t.type             = q.value(3).toString();
    t.montant          = q.value(4).toLongLong();
    t.date             = QDate::fromString(q.value(5).toString(), Qt::ISODate);
    t.description      = q.value(6).toString();
    t.recurrenceId     = q.value(7).toInt();
    t.compteNom        = q.value(8).toString();
    t.categorieNom     = q.value(9).toString();
    t.categorieCouleur = q.value(10).toString();
    return t;
}

TransactionRecurrente DatabaseManager::recurrenceDepuis(const QSqlQuery &q)
{
    TransactionRecurrente r;
    r.id                = q.value(0).toInt();
    r.libelle           = q.value(1).toString();
    r.compteId          = q.value(2).toInt();
    r.categorieId       = q.value(3).toInt();
    r.type              = q.value(4).toString();
    r.montant           = q.value(5).toLongLong();
    r.frequence         = q.value(6).toString();
    r.prochaineEcheance = QDate::fromString(q.value(7).toString(), Qt::ISODate);
    r.active            = q.value(8).toInt() != 0;
    return r;
}

// ---- Transactions SQL imbriquables -----------------------------------------
bool DatabaseManager::commencerTransaction()
{
    if (m_profondeurTx == 0) {
        if (!m_db.transaction()) {
            signalerErreur(QStringLiteral("Transaction"), m_db.lastError().text());
            return false;
        }
        m_txEchouee = false;
    }
    ++m_profondeurTx;
    return true;
}

bool DatabaseManager::validerTransaction()
{
    if (m_profondeurTx <= 0) return false;
    --m_profondeurTx;
    if (m_profondeurTx > 0) return !m_txEchouee;       // niveau interne : le niveau externe decidera

    if (m_txEchouee) {
        m_db.rollback();
        m_txEchouee = false;
        return false;
    }
    if (!m_db.commit()) {
        signalerErreur(QStringLiteral("Validation de la transaction"), m_db.lastError().text());
        m_db.rollback();
        return false;
    }
    return true;
}

void DatabaseManager::annulerTransaction()
{
    if (m_profondeurTx <= 0) return;
    --m_profondeurTx;
    if (m_profondeurTx == 0) {
        m_db.rollback();
        m_txEchouee = false;
    } else {
        m_txEchouee = true;                            // force l'annulation globale
    }
}

// ============================================================================
//  Comptes
// ============================================================================
int DatabaseManager::ajouterCompte(const Compte &c)
{
    if (c.nom.trimmed().isEmpty()) {
        signalerErreur(QStringLiteral("Compte"), QStringLiteral("Le nom du compte ne peut pas \u00eatre vide."));
        return -1;
    }
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "INSERT INTO comptes (nom, type, solde_initial, ordre_affichage) "
            "VALUES (:nom, :type, :solde, (SELECT COALESCE(MAX(ordre_affichage), -1) + 1 FROM comptes))")))
        return -1;
    q.bindValue(QStringLiteral(":nom"), c.nom.trimmed());
    q.bindValue(QStringLiteral(":type"), c.type.isEmpty() ? QStringLiteral("Portefeuille") : c.type);
    q.bindValue(QStringLiteral(":solde"), c.soldeInitial);
    if (!executer(q)) return -1;
    return q.lastInsertId().toInt();
}

bool DatabaseManager::modifierCompte(const Compte &c)
{
    if (c.nom.trimmed().isEmpty()) {
        signalerErreur(QStringLiteral("Compte"), QStringLiteral("Le nom du compte ne peut pas \u00eatre vide."));
        return false;
    }
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "UPDATE comptes SET nom = :nom, type = :type, solde_initial = :solde WHERE id = :id")))
        return false;
    q.bindValue(QStringLiteral(":nom"), c.nom.trimmed());
    q.bindValue(QStringLiteral(":type"), c.type.isEmpty() ? QStringLiteral("Portefeuille") : c.type);
    q.bindValue(QStringLiteral(":solde"), c.soldeInitial);
    q.bindValue(QStringLiteral(":id"), c.id);
    if (!executer(q)) return false;
    if (q.numRowsAffected() == 0) {
        signalerErreur(QStringLiteral("Compte"), QStringLiteral("Compte introuvable."));
        return false;
    }
    return true;
}

bool DatabaseManager::supprimerCompte(int id)
{
    TxScope tx(*this);
    if (!tx.ouverte()) return false;

    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral("DELETE FROM comptes WHERE id = :id"))) return false;
    q.bindValue(QStringLiteral(":id"), id);
    if (!executer(q)) return false;
    if (q.numRowsAffected() == 0) {
        signalerErreur(QStringLiteral("Compte"), QStringLiteral("Compte introuvable."));
        return false;
    }
    // Les transactions du compte sont supprimees par ON DELETE CASCADE.
    if (!recompacterOrdreComptes()) return false;
    return tx.commit();
}

int DatabaseManager::nombreTransactionsCompte(int id) const
{
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral("SELECT COUNT(*) FROM transactions WHERE compte_id = :id"))) return 0;
    q.bindValue(QStringLiteral(":id"), id);
    if (!executer(q) || !q.next()) return 0;
    return q.value(0).toInt();
}

bool DatabaseManager::recompacterOrdreComptes()
{
    QList<int> ids;
    {
        QSqlQuery q = requete();
        if (!q.exec(QStringLiteral("SELECT id FROM comptes ORDER BY ordre_affichage, id"))) {
            signalerErreur(QStringLiteral("Comptes"), q.lastError().text());
            return false;
        }
        while (q.next()) ids << q.value(0).toInt();
    }
    return mettreAJourOrdreComptes(ids);
}

bool DatabaseManager::mettreAJourOrdreComptes(const QList<int> &ids)
{
    int total = 0;
    {
        QSqlQuery q = requete();
        if (!q.exec(QStringLiteral("SELECT COUNT(*) FROM comptes")) || !q.next()) {
            signalerErreur(QStringLiteral("Comptes"), q.lastError().text());
            return false;
        }
        total = q.value(0).toInt();
    }
    QSet<int> idsUniques;                                   // (constructeur QSet(it,it) absent avant Qt 5.14)
    for (int id : ids) idsUniques.insert(id);
    if (ids.size() != total || idsUniques.size() != total) {
        signalerErreur(QStringLiteral("Comptes"),
                       QStringLiteral("La liste d'ordre doit contenir chaque compte exactement une fois."));
        return false;
    }

    TxScope tx(*this);
    if (!tx.ouverte()) return false;
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral("UPDATE comptes SET ordre_affichage = :o WHERE id = :id"))) return false;
    for (int i = 0; i < ids.size(); ++i) {
        q.bindValue(QStringLiteral(":o"), i);
        q.bindValue(QStringLiteral(":id"), ids.at(i));
        if (!executer(q)) return false;
        if (q.numRowsAffected() != 1) {
            signalerErreur(QStringLiteral("Comptes"), QStringLiteral("Compte introuvable dans la liste d'ordre."));
            return false;
        }
    }
    return tx.commit();
}

bool DatabaseManager::deplacerCompte(int id, bool versLeHaut)
{
    QList<int> ids;
    for (const Compte &c : listerComptes()) ids << c.id;
    const int i = ids.indexOf(id);
    if (i < 0) {
        signalerErreur(QStringLiteral("Compte"), QStringLiteral("Compte introuvable."));
        return false;
    }
    const int j = versLeHaut ? i - 1 : i + 1;
    if (j < 0 || j >= ids.size()) return true;          // deja en bout de liste : rien a faire
    std::swap(ids[i], ids[j]);                             // (swapItemsAt absent avant Qt 5.13)
    return mettreAJourOrdreComptes(ids);
}

QList<Compte> DatabaseManager::listerComptes() const
{
    QList<Compte> res;
    QSqlQuery q = requete();
    if (!q.exec(QStringLiteral(
            "SELECT id, nom, type, solde_initial, ordre_affichage FROM comptes "
            "ORDER BY ordre_affichage, id"))) {
        signalerErreur(QStringLiteral("Comptes"), q.lastError().text());
        return res;
    }
    while (q.next()) {
        Compte c;
        c.id = q.value(0).toInt();
        c.nom = q.value(1).toString();
        c.type = q.value(2).toString();
        c.soldeInitial = q.value(3).toLongLong();
        c.ordreAffichage = q.value(4).toInt();
        res << c;
    }
    return res;
}

bool DatabaseManager::chargerCompte(int id, Compte &out) const
{
    for (const Compte &c : listerComptes())
        if (c.id == id) { out = c; return true; }
    return false;
}

qint64 DatabaseManager::soldeActuel(int compteId) const
{
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "SELECT c.solde_initial + COALESCE(SUM(CASE t.type_op WHEN 'revenu' THEN t.montant "
            "ELSE -t.montant END), 0) "
            "FROM comptes c LEFT JOIN transactions t ON t.compte_id = c.id "
            "WHERE c.id = :id GROUP BY c.id")))
        return 0;
    q.bindValue(QStringLiteral(":id"), compteId);
    if (!executer(q) || !q.next()) return 0;
    return q.value(0).toLongLong();
}

qint64 DatabaseManager::patrimoineTotal() const
{
    QSqlQuery q = requete();
    if (!q.exec(QStringLiteral(
            "SELECT (SELECT COALESCE(SUM(solde_initial), 0) FROM comptes) + "
            "       (SELECT COALESCE(SUM(CASE type_op WHEN 'revenu' THEN montant ELSE -montant END), 0) "
            "        FROM transactions)")) || !q.next()) {
        signalerErreur(QStringLiteral("Patrimoine"), q.lastError().text());
        return 0;
    }
    return q.value(0).toLongLong();
}

// ============================================================================
//  Categories / budgets
// ============================================================================
int DatabaseManager::ajouterCategorie(const Categorie &c)
{
    if (c.nom.trimmed().isEmpty()) {
        signalerErreur(QStringLiteral("Cat\u00e9gorie"), QStringLiteral("Le nom de la cat\u00e9gorie ne peut pas \u00eatre vide."));
        return -1;
    }
    if (c.plafondMensuel < 0) {
        signalerErreur(QStringLiteral("Cat\u00e9gorie"), QStringLiteral("Le plafond ne peut pas \u00eatre n\u00e9gatif."));
        return -1;
    }
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "INSERT INTO categories (nom, code_couleur, plafond_mensuel) VALUES (:nom, :couleur, :plafond)")))
        return -1;
    q.bindValue(QStringLiteral(":nom"), c.nom.trimmed());
    q.bindValue(QStringLiteral(":couleur"), couleurSure(c.codeCouleur));
    q.bindValue(QStringLiteral(":plafond"), c.plafondMensuel > 0 ? QVariant(c.plafondMensuel) : QVariant());
    if (!executer(q)) return -1;
    return q.lastInsertId().toInt();
}

bool DatabaseManager::modifierCategorie(const Categorie &c)
{
    if (c.nom.trimmed().isEmpty() || c.plafondMensuel < 0) {
        signalerErreur(QStringLiteral("Cat\u00e9gorie"), QStringLiteral("Nom vide ou plafond n\u00e9gatif."));
        return false;
    }
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "UPDATE categories SET nom = :nom, code_couleur = :couleur, plafond_mensuel = :plafond "
            "WHERE id = :id")))
        return false;
    q.bindValue(QStringLiteral(":nom"), c.nom.trimmed());
    q.bindValue(QStringLiteral(":couleur"), couleurSure(c.codeCouleur));
    q.bindValue(QStringLiteral(":plafond"), c.plafondMensuel > 0 ? QVariant(c.plafondMensuel) : QVariant());
    q.bindValue(QStringLiteral(":id"), c.id);
    if (!executer(q)) return false;
    if (q.numRowsAffected() == 0) {
        signalerErreur(QStringLiteral("Cat\u00e9gorie"), QStringLiteral("Cat\u00e9gorie introuvable."));
        return false;
    }
    return true;
}

bool DatabaseManager::supprimerCategorie(int id)
{
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral("DELETE FROM categories WHERE id = :id"))) return false;
    q.bindValue(QStringLiteral(":id"), id);
    if (!executer(q)) return false;
    if (q.numRowsAffected() == 0) {
        signalerErreur(QStringLiteral("Cat\u00e9gorie"), QStringLiteral("Cat\u00e9gorie introuvable."));
        return false;
    }
    return true;                                       // ON DELETE SET NULL sur les transactions
}

QList<Categorie> DatabaseManager::listerCategories() const
{
    QList<Categorie> res;
    QSqlQuery q = requete();
    if (!q.exec(QStringLiteral(
            "SELECT id, nom, code_couleur, COALESCE(plafond_mensuel, 0) FROM categories ORDER BY nom COLLATE NOCASE"))) {
        signalerErreur(QStringLiteral("Categories"), q.lastError().text());
        return res;
    }
    while (q.next()) {
        Categorie c;
        c.id = q.value(0).toInt();
        c.nom = q.value(1).toString();
        c.codeCouleur = q.value(2).toString();
        c.plafondMensuel = q.value(3).toLongLong();
        res << c;
    }
    return res;
}

bool DatabaseManager::chargerCategorie(int id, Categorie &out) const
{
    for (const Categorie &c : listerCategories())
        if (c.id == id) { out = c; return true; }
    return false;
}

qint64 DatabaseManager::depensesCategorieMois(int categorieId, int annee, int mois) const
{
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "SELECT COALESCE(SUM(montant), 0) FROM transactions "
            "WHERE categorie_id = :cat AND type_op = 'depense' AND date_op >= :d AND date_op < :f")))
        return 0;
    q.bindValue(QStringLiteral(":cat"), categorieId);
    q.bindValue(QStringLiteral(":d"), debutPeriode(annee, mois));
    q.bindValue(QStringLiteral(":f"), finPeriode(annee, mois));
    if (!executer(q) || !q.next()) return 0;
    return q.value(0).toLongLong();
}

int DatabaseManager::idCategorieParNom(const QString &nom, const QString &couleur)
{
    for (const Categorie &c : listerCategories())
        if (c.nom == nom) return c.id;
    Categorie c;
    c.nom = nom;
    c.codeCouleur = couleur;
    return ajouterCategorie(c);
}

// ============================================================================
//  Transactions
// ============================================================================
int DatabaseManager::ajouterTransaction(const Transaction &t)
{
    if (t.compteId <= 0 || t.montant <= 0 || !typeValide(t.type) || !t.date.isValid()) {
        signalerErreur(QStringLiteral("Transaction"),
                       QStringLiteral("Compte, montant (> 0), type et date valides sont obligatoires."));
        return -1;
    }
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "INSERT INTO transactions (compte_id, categorie_id, type_op, montant, date_op, description, recurrence_id) "
            "VALUES (:compte, :cat, :type, :montant, :date, :desc, :rec)")))
        return -1;
    q.bindValue(QStringLiteral(":compte"), t.compteId);
    q.bindValue(QStringLiteral(":cat"), nullSiZero(t.categorieId));
    q.bindValue(QStringLiteral(":type"), t.type);
    q.bindValue(QStringLiteral(":montant"), t.montant);
    q.bindValue(QStringLiteral(":date"), t.date.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":desc"), texteNonNul(t.description));
    q.bindValue(QStringLiteral(":rec"), nullSiZero(t.recurrenceId));
    if (!executer(q)) return -1;
    return q.lastInsertId().toInt();
}

bool DatabaseManager::modifierTransaction(const Transaction &t)
{
    if (t.compteId <= 0 || t.montant <= 0 || !typeValide(t.type) || !t.date.isValid()) {
        signalerErreur(QStringLiteral("Transaction"),
                       QStringLiteral("Compte, montant (> 0), type et date valides sont obligatoires."));
        return false;
    }
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "UPDATE transactions SET compte_id = :compte, categorie_id = :cat, type_op = :type, "
            "montant = :montant, date_op = :date, description = :desc WHERE id = :id")))
        return false;
    q.bindValue(QStringLiteral(":compte"), t.compteId);
    q.bindValue(QStringLiteral(":cat"), nullSiZero(t.categorieId));
    q.bindValue(QStringLiteral(":type"), t.type);
    q.bindValue(QStringLiteral(":montant"), t.montant);
    q.bindValue(QStringLiteral(":date"), t.date.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":desc"), texteNonNul(t.description));
    q.bindValue(QStringLiteral(":id"), t.id);
    if (!executer(q)) return false;
    if (q.numRowsAffected() == 0) {
        signalerErreur(QStringLiteral("Transaction"), QStringLiteral("Transaction introuvable."));
        return false;
    }
    return true;
}

bool DatabaseManager::supprimerTransaction(int id)
{
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral("DELETE FROM transactions WHERE id = :id"))) return false;
    q.bindValue(QStringLiteral(":id"), id);
    if (!executer(q)) return false;
    if (q.numRowsAffected() == 0) {
        signalerErreur(QStringLiteral("Transaction"), QStringLiteral("Transaction introuvable."));
        return false;
    }
    return true;
}

bool DatabaseManager::chargerTransaction(int id, Transaction &out) const
{
    QSqlQuery q = requete();
    if (!preparer(q, kSelectTransactions + QStringLiteral("WHERE t.id = :id"))) return false;
    q.bindValue(QStringLiteral(":id"), id);
    if (!executer(q) || !q.next()) return false;
    out = transactionDepuis(q);
    return true;
}

QList<Transaction> DatabaseManager::rechercherTransactions(int annee, int mois, int compteId,
                                                           int categorieId, const QString &typeOp,
                                                           const QString &motCle) const
{
    FiltreTransactions f;
    f.annee = annee; f.mois = mois; f.compteId = compteId;
    f.categorieId = categorieId; f.typeOp = typeOp; f.motCle = motCle;
    return rechercherTransactions(f);
}

QList<Transaction> DatabaseManager::rechercherTransactions(const FiltreTransactions &f) const
{
    QList<Transaction> res;

    // Clause WHERE construite dynamiquement, mais UNIQUEMENT avec des morceaux
    // de SQL fixes : toutes les valeurs passent par bindValue().
    QStringList conditions;
    QList<QPair<QString, QVariant>> liaisons;

    if (f.annee > 0) {
        conditions << QStringLiteral("t.date_op >= :debut AND t.date_op < :fin");
        liaisons << qMakePair(QStringLiteral(":debut"), QVariant(debutPeriode(f.annee, f.mois)));
        liaisons << qMakePair(QStringLiteral(":fin"), QVariant(finPeriode(f.annee, f.mois)));
    } else if (f.mois >= 1 && f.mois <= 12) {
        conditions << QStringLiteral("substr(t.date_op, 6, 2) = :mm");
        liaisons << qMakePair(QStringLiteral(":mm"), QVariant(QStringLiteral("%1").arg(f.mois, 2, 10, QLatin1Char('0'))));
    }
    if (f.dateDebut.isValid()) {
        conditions << QStringLiteral("t.date_op >= :dd");
        liaisons << qMakePair(QStringLiteral(":dd"), QVariant(f.dateDebut.toString(Qt::ISODate)));
    }
    if (f.dateFin.isValid()) {
        conditions << QStringLiteral("t.date_op <= :df");
        liaisons << qMakePair(QStringLiteral(":df"), QVariant(f.dateFin.toString(Qt::ISODate)));
    }
    if (f.compteId > 0) {
        conditions << QStringLiteral("t.compte_id = :compte");
        liaisons << qMakePair(QStringLiteral(":compte"), QVariant(f.compteId));
    }
    if (f.categorieId > 0) {
        conditions << QStringLiteral("t.categorie_id = :cat");
        liaisons << qMakePair(QStringLiteral(":cat"), QVariant(f.categorieId));
    } else if (f.categorieId < 0) {
        conditions << QStringLiteral("t.categorie_id IS NULL");
    }
    if (typeValide(f.typeOp)) {
        conditions << QStringLiteral("t.type_op = :type");
        liaisons << qMakePair(QStringLiteral(":type"), QVariant(f.typeOp));
    }

    const QString jetons = normaliser(f.motCle.trimmed());
    const bool aMotCle = !jetons.isEmpty();

    QString sql = kSelectTransactions;
    if (!conditions.isEmpty()) sql += QStringLiteral("WHERE ") + conditions.join(QStringLiteral(" AND ")) + QLatin1Char(' ');
    sql += QStringLiteral("ORDER BY t.date_op DESC, t.id DESC");
    if (f.limite > 0 && !aMotCle) sql += QStringLiteral(" LIMIT %1").arg(f.limite);

    QSqlQuery q = requete();
    if (!preparer(q, sql)) return res;
    for (const auto &l : liaisons) q.bindValue(l.first, l.second);
    if (!executer(q)) return res;

    // Le mot-cle est applique ici (et non via LIKE) car le LIKE de SQLite ignore
    // la casse uniquement pour l'ASCII : "Epicerie" ne trouverait pas "epicerie".
    // Chaque mot du mot-cle doit apparaitre (description, categorie, compte, montant).
    QStringList mots;                                       // (Qt::SkipEmptyParts absent avant Qt 5.14)
    const QStringList brut = jetons.split(QLatin1Char(' '));
    for (const QString &m : brut)
        if (!m.isEmpty()) mots << m;
    while (q.next()) {
        Transaction t = transactionDepuis(q);
        if (aMotCle) {
            const QString meule = normaliser(t.description + QLatin1Char(' ') + t.categorieNom
                                             + QLatin1Char(' ') + t.compteNom + QLatin1Char(' ')
                                             + QString::number(t.montant));
            bool tous = true;
            for (const QString &m : mots)
                if (!meule.contains(m)) { tous = false; break; }
            if (!tous) continue;
        }
        res << t;
        if (aMotCle && f.limite > 0 && res.size() >= f.limite) break;
    }
    return res;
}

QList<Transaction> DatabaseManager::dernieresTransactions(int n) const
{
    FiltreTransactions f;
    f.limite = n;
    return rechercherTransactions(f);
}

// ============================================================================
//  Transactions recurrentes
// ============================================================================
static bool recurrenceValide(const TransactionRecurrente &r)
{
    return !r.libelle.trimmed().isEmpty() && r.compteId > 0 && r.montant > 0
        && typeValide(r.type) && freqValide(r.frequence) && r.prochaineEcheance.isValid();
}

int DatabaseManager::ajouterRecurrence(const TransactionRecurrente &r)
{
    if (!recurrenceValide(r)) {
        signalerErreur(QStringLiteral("R\u00e9currence"),
                       QStringLiteral("Libell\u00e9, compte, montant (> 0), type, fr\u00e9quence et \u00e9ch\u00e9ance sont obligatoires."));
        return -1;
    }
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "INSERT INTO transactions_recurrentes "
            "(libelle, compte_id, categorie_id, type_op, montant, frequence, prochaine_echeance, active) "
            "VALUES (:lib, :compte, :cat, :type, :montant, :freq, :ech, :actif)")))
        return -1;
    q.bindValue(QStringLiteral(":lib"), r.libelle.trimmed());
    q.bindValue(QStringLiteral(":compte"), r.compteId);
    q.bindValue(QStringLiteral(":cat"), nullSiZero(r.categorieId));
    q.bindValue(QStringLiteral(":type"), r.type);
    q.bindValue(QStringLiteral(":montant"), r.montant);
    q.bindValue(QStringLiteral(":freq"), r.frequence);
    q.bindValue(QStringLiteral(":ech"), r.prochaineEcheance.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":actif"), r.active ? 1 : 0);
    if (!executer(q)) return -1;
    return q.lastInsertId().toInt();
}

bool DatabaseManager::modifierRecurrence(const TransactionRecurrente &r)
{
    if (!recurrenceValide(r)) {
        signalerErreur(QStringLiteral("R\u00e9currence"),
                       QStringLiteral("Libell\u00e9, compte, montant (> 0), type, fr\u00e9quence et \u00e9ch\u00e9ance sont obligatoires."));
        return false;
    }
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "UPDATE transactions_recurrentes SET libelle = :lib, compte_id = :compte, categorie_id = :cat, "
            "type_op = :type, montant = :montant, frequence = :freq, prochaine_echeance = :ech, active = :actif "
            "WHERE id = :id")))
        return false;
    q.bindValue(QStringLiteral(":lib"), r.libelle.trimmed());
    q.bindValue(QStringLiteral(":compte"), r.compteId);
    q.bindValue(QStringLiteral(":cat"), nullSiZero(r.categorieId));
    q.bindValue(QStringLiteral(":type"), r.type);
    q.bindValue(QStringLiteral(":montant"), r.montant);
    q.bindValue(QStringLiteral(":freq"), r.frequence);
    q.bindValue(QStringLiteral(":ech"), r.prochaineEcheance.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":actif"), r.active ? 1 : 0);
    q.bindValue(QStringLiteral(":id"), r.id);
    if (!executer(q)) return false;
    if (q.numRowsAffected() == 0) {
        signalerErreur(QStringLiteral("R\u00e9currence"), QStringLiteral("R\u00e9currence introuvable."));
        return false;
    }
    return true;
}

bool DatabaseManager::supprimerRecurrence(int id)
{
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral("DELETE FROM transactions_recurrentes WHERE id = :id"))) return false;
    q.bindValue(QStringLiteral(":id"), id);
    if (!executer(q)) return false;
    if (q.numRowsAffected() == 0) {
        signalerErreur(QStringLiteral("R\u00e9currence"), QStringLiteral("R\u00e9currence introuvable."));
        return false;
    }
    return true;                                       // les transactions deja generees sont conservees
}

QList<TransactionRecurrente> DatabaseManager::listerRecurrences() const
{
    QList<TransactionRecurrente> res;
    QSqlQuery q = requete();
    if (!q.exec(QStringLiteral(
            "SELECT id, libelle, compte_id, COALESCE(categorie_id, 0), type_op, montant, frequence, "
            "prochaine_echeance, active FROM transactions_recurrentes ORDER BY prochaine_echeance, id"))) {
        signalerErreur(QStringLiteral("R\u00e9currences"), q.lastError().text());
        return res;
    }
    while (q.next()) res << recurrenceDepuis(q);
    return res;
}

int DatabaseManager::genererEcheancesDues(const QDate &aujourdhui)
{
    if (!aujourdhui.isValid()) return -1;

    QList<TransactionRecurrente> dues;
    for (const TransactionRecurrente &r : listerRecurrences())
        if (r.active && r.prochaineEcheance <= aujourdhui) dues << r;
    if (dues.isEmpty()) return 0;

    TxScope tx(*this);
    if (!tx.ouverte()) return -1;

    int crees = 0;
    for (const TransactionRecurrente &r : dues) {
        QDate d = r.prochaineEcheance;
        int k = 0;
        while (d <= aujourdhui) {
            Transaction t;
            t.compteId = r.compteId;
            t.categorieId = r.categorieId;
            t.type = r.type;
            t.montant = r.montant;
            t.date = d;
            t.description = r.libelle;
            t.recurrenceId = r.id;
            if (ajouterTransaction(t) < 0) return -1;     // TxScope annule tout
            ++crees;
            ++k;
            d = occurrence(r.prochaineEcheance, r.frequence, k);
            if (!d.isValid() || k > 5000) {               // garde-fou anti boucle infinie
                signalerErreur(QStringLiteral("R\u00e9currence"), QStringLiteral("Fr\u00e9quence invalide ou trop de rattrapages."));
                return -1;
            }
        }
        QSqlQuery q = requete();
        if (!preparer(q, QStringLiteral(
                "UPDATE transactions_recurrentes SET prochaine_echeance = :ech WHERE id = :id")))
            return -1;
        q.bindValue(QStringLiteral(":ech"), d.toString(Qt::ISODate));
        q.bindValue(QStringLiteral(":id"), r.id);
        if (!executer(q)) return -1;
    }
    return tx.commit() ? crees : -1;
}

// ============================================================================
//  Agregats
// ============================================================================
QVector<BilanMensuel> DatabaseManager::bilanAnnuel(int annee) const
{
    QVector<BilanMensuel> res(12);
    for (int i = 0; i < 12; ++i) res[i].mois = i + 1;

    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "SELECT CAST(substr(date_op, 6, 2) AS INTEGER) AS m, type_op, SUM(montant) "
            "FROM transactions WHERE date_op >= :d AND date_op < :f GROUP BY m, type_op")))
        return res;
    q.bindValue(QStringLiteral(":d"), debutPeriode(annee, 0));
    q.bindValue(QStringLiteral(":f"), finPeriode(annee, 0));
    if (!executer(q)) return res;
    while (q.next()) {
        const int m = q.value(0).toInt();
        if (m < 1 || m > 12) continue;
        if (q.value(1).toString() == Ops::Revenu) res[m - 1].revenus  = q.value(2).toLongLong();
        else                                      res[m - 1].depenses = q.value(2).toLongLong();
    }
    return res;
}

QList<RepartitionCategorie> DatabaseManager::repartitionCategories(int annee, int mois,
                                                                   const QString &typeOp) const
{
    QList<RepartitionCategorie> res;
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "SELECT COALESCE(k.id, 0), COALESCE(k.nom, 'Sans cat\u00e9gorie'), "
            "       COALESCE(k.code_couleur, '#888888'), SUM(t.montant) AS total "
            "FROM transactions t LEFT JOIN categories k ON k.id = t.categorie_id "
            "WHERE t.type_op = :type AND t.date_op >= :d AND t.date_op < :f "
            "GROUP BY k.id ORDER BY total DESC")))
        return res;
    q.bindValue(QStringLiteral(":type"), typeValide(typeOp) ? typeOp : Ops::Depense);
    q.bindValue(QStringLiteral(":d"), debutPeriode(annee, mois));
    q.bindValue(QStringLiteral(":f"), finPeriode(annee, mois));
    if (!executer(q)) return res;
    while (q.next()) {
        RepartitionCategorie r;
        r.categorieId = q.value(0).toInt();
        r.nom = q.value(1).toString();
        r.codeCouleur = q.value(2).toString();
        r.total = q.value(3).toLongLong();
        res << r;
    }
    return res;
}

BilanMensuel DatabaseManager::totauxPeriode(int annee, int mois) const
{
    BilanMensuel b;
    b.mois = mois;
    QSqlQuery q = requete();
    if (!preparer(q, QStringLiteral(
            "SELECT COALESCE(SUM(CASE type_op WHEN 'revenu' THEN montant END), 0), "
            "       COALESCE(SUM(CASE type_op WHEN 'depense' THEN montant END), 0) "
            "FROM transactions WHERE date_op >= :d AND date_op < :f")))
        return b;
    q.bindValue(QStringLiteral(":d"), debutPeriode(annee, mois));
    q.bindValue(QStringLiteral(":f"), finPeriode(annee, mois));
    if (!executer(q) || !q.next()) return b;
    b.revenus = q.value(0).toLongLong();
    b.depenses = q.value(1).toLongLong();
    return b;
}

BilanMensuel DatabaseManager::totauxPeriode(const QDate &debut, const QDate &fin) const
{
    BilanMensuel b;
    QString sql = QStringLiteral(
        "SELECT COALESCE(SUM(CASE type_op WHEN 'revenu' THEN montant END), 0), "
        "       COALESCE(SUM(CASE type_op WHEN 'depense' THEN montant END), 0) FROM transactions");
    QStringList cond;
    if (debut.isValid()) cond << QStringLiteral("date_op >= :d");
    if (fin.isValid())   cond << QStringLiteral("date_op <= :f");
    if (!cond.isEmpty()) sql += QStringLiteral(" WHERE ") + cond.join(QStringLiteral(" AND "));
    QSqlQuery q = requete();
    if (!preparer(q, sql)) return b;
    if (debut.isValid()) q.bindValue(QStringLiteral(":d"), debut.toString(Qt::ISODate));
    if (fin.isValid())   q.bindValue(QStringLiteral(":f"), fin.toString(Qt::ISODate));
    if (!executer(q) || !q.next()) return b;
    b.revenus = q.value(0).toLongLong();
    b.depenses = q.value(1).toLongLong();
    return b;
}

QList<RepartitionCategorie> DatabaseManager::repartitionCategories(const QDate &debut, const QDate &fin,
                                                                   const QString &typeOp) const
{
    QList<RepartitionCategorie> res;
    QString sql = QStringLiteral(
        "SELECT COALESCE(k.id, 0), COALESCE(k.nom, 'Sans cat\u00e9gorie'), "
        "       COALESCE(k.code_couleur, '#888888'), SUM(t.montant) AS total "
        "FROM transactions t LEFT JOIN categories k ON k.id = t.categorie_id WHERE t.type_op = :type");
    if (debut.isValid()) sql += QStringLiteral(" AND t.date_op >= :d");
    if (fin.isValid())   sql += QStringLiteral(" AND t.date_op <= :f");
    sql += QStringLiteral(" GROUP BY k.id ORDER BY total DESC");
    QSqlQuery q = requete();
    if (!preparer(q, sql)) return res;
    q.bindValue(QStringLiteral(":type"), typeValide(typeOp) ? typeOp : Ops::Depense);
    if (debut.isValid()) q.bindValue(QStringLiteral(":d"), debut.toString(Qt::ISODate));
    if (fin.isValid())   q.bindValue(QStringLiteral(":f"), fin.toString(Qt::ISODate));
    if (!executer(q)) return res;
    while (q.next()) {
        RepartitionCategorie r;
        r.categorieId = q.value(0).toInt();
        r.nom = q.value(1).toString();
        r.codeCouleur = q.value(2).toString();
        r.total = q.value(3).toLongLong();
        res << r;
    }
    return res;
}

// ============================================================================
//  Donnees / maintenance
// ============================================================================
bool DatabaseManager::reinitialiserDonnees()
{
    TxScope tx(*this);
    if (!tx.ouverte()) return false;

    // Ordre : les tables "enfants" d'abord (les cles etrangeres sont actives).
    const QStringList tables = { QStringLiteral("transactions"),
                                 QStringLiteral("transactions_recurrentes"),
                                 QStringLiteral("comptes"),
                                 QStringLiteral("categories") };
    for (const QString &t : tables)
        if (!executerSimple(QStringLiteral("DELETE FROM ") + t)) return false;

    // Remet a zero les compteurs AUTOINCREMENT (les ids repartent de 1).
    if (!executerSimple(QStringLiteral("DELETE FROM sqlite_sequence"))) return false;

    // L'application doit etre utilisable juste apres : on remet les categories de base.
    if (!insererCategoriesParDefaut()) return false;
    if (!tx.commit()) return false;

    executerSimple(QStringLiteral("VACUUM"));          // recupere l'espace disque ; non bloquant
    return true;
}

bool DatabaseManager::sauvegarderVers(const QString &destination)
{
    if (!estOuverte() || m_chemin == kMemoire) {
        signalerErreur(QStringLiteral("Sauvegarde"), QStringLiteral("Aucune base sur disque \u00e0 sauvegarder."));
        return false;
    }
    if (m_profondeurTx > 0) {
        signalerErreur(QStringLiteral("Sauvegarde"), QStringLiteral("Une op\u00e9ration est en cours."));
        return false;
    }
    if (QFileInfo(destination).absoluteFilePath() == QFileInfo(m_chemin).absoluteFilePath()) {
        signalerErreur(QStringLiteral("Sauvegarde"), QStringLiteral("La destination est la base elle-m\u00eame."));
        return false;
    }
    if (QFile::exists(destination) && !QFile::remove(destination)) {
        signalerErreur(QStringLiteral("Sauvegarde"), QStringLiteral("Impossible d'\u00e9craser le fichier de destination."));
        return false;
    }
    if (!QFile::copy(m_chemin, destination)) {
        signalerErreur(QStringLiteral("Sauvegarde"), QStringLiteral("La copie du fichier a \u00e9chou\u00e9."));
        return false;
    }
    return true;
}

bool DatabaseManager::restaurerDepuis(const QString &source)
{
    if (!estOuverte() || m_chemin == kMemoire) {
        signalerErreur(QStringLiteral("Restauration"), QStringLiteral("Aucune base sur disque ouverte."));
        return false;
    }
    QFile f(source);
    if (!f.open(QIODevice::ReadOnly) || f.read(16) != QByteArray("SQLite format 3\0", 16)) {
        signalerErreur(QStringLiteral("Restauration"), QStringLiteral("Le fichier choisi n'est pas une base SQLite."));
        return false;
    }
    f.close();

    const QString cible = m_chemin;
    const QString filet = cible + QStringLiteral(".avant-restauration");
    fermer();
    QFile::remove(filet);
    QFile::copy(cible, filet);                         // filet de securite
    QFile::remove(cible);
    if (!QFile::copy(source, cible)) {
        QFile::copy(filet, cible);
        initialiserBase(cible);
        signalerErreur(QStringLiteral("Restauration"), QStringLiteral("La copie a \u00e9chou\u00e9 ; base d'origine rouverte."));
        return false;
    }
    if (!initialiserBase(cible)) {
        const QString detail = m_derniereErreur;
        QFile::remove(cible);
        QFile::copy(filet, cible);
        initialiserBase(cible);
        signalerErreur(QStringLiteral("Restauration"), detail);
        return false;
    }
    return true;
}

bool DatabaseManager::chargerDonneesDemo(int annee, int transactionsParMois)
{
    TxScope tx(*this);
    if (!tx.ouverte()) return false;

    // --- Comptes ---
    auto creerCompte = [&](const QString &nom, const QString &type, qint64 solde) {
        Compte c; c.nom = nom; c.type = type; c.soldeInitial = solde;
        return ajouterCompte(c);
    };
    const int mm  = creerCompte(QStringLiteral("MTN MoMo"),  QStringLiteral("Mobile Money"),  150000);
    const int eps = creerCompte(QStringLiteral("Epargne"),   QStringLiteral("Epargne"),       500000);
    const int pf  = creerCompte(QStringLiteral("Portefeuille"), QStringLiteral("Portefeuille"), 25000);
    if (mm < 0 || eps < 0 || pf < 0) return false;

    // --- Categories (creees si absentes) + plafonds ---
    struct Cat { QString nom; QString couleur; qint64 plafond; QStringList libelles; qint64 min; qint64 max; };
    QVector<Cat> cats = {
        { QStringLiteral("Alimentation"), QStringLiteral("#E67E22"), 60000,
          { QStringLiteral("Marche"), QStringLiteral("Supermarche"), QStringLiteral("Restaurant"), QStringLiteral("Boulangerie") }, 1000, 6000 },
        { QStringLiteral("Transport"),    QStringLiteral("#3498DB"), 25000,
          { QStringLiteral("Zemidjan"), QStringLiteral("Carburant"), QStringLiteral("Taxi") }, 500, 3000 },
        { QStringLiteral("Loisirs"),      QStringLiteral("#1ABC9C"), 20000,
          { QStringLiteral("Cinema"), QStringLiteral("Sortie"), QStringLiteral("Jeux") }, 1500, 8000 },
        { QStringLiteral("Factures"),     QStringLiteral("#7F8C8D"), 30000,
          { QStringLiteral("Electricite"), QStringLiteral("Eau"), QStringLiteral("Internet") }, 3000, 12000 },
        { QStringLiteral("Sant\u00e9"),   QStringLiteral("#E74C3C"), 0,
          { QStringLiteral("Pharmacie"), QStringLiteral("Consultation") }, 2000, 10000 },
    };
    QHash<QString, int> ids;
    for (const Cat &c : cats) {
        const int id = idCategorieParNom(c.nom, c.couleur);
        if (id < 0) return false;
        ids.insert(c.nom, id);
        Categorie cat;
        if (!chargerCategorie(id, cat)) return false;
        cat.plafondMensuel = c.plafond;
        if (!modifierCategorie(cat)) return false;
    }
    const int idLogement = idCategorieParNom(QStringLiteral("Logement"), QStringLiteral("#9B59B6"));
    const int idSalaire  = idCategorieParNom(QStringLiteral("Salaire"),  QStringLiteral("#2ECC71"));
    if (idLogement < 0 || idSalaire < 0) return false;

    // --- Transactions : graine fixe => jeu de donnees reproductible ---
    QRandomGenerator rng(20261211u);
    const int listeComptes[3] = { mm, pf, mm };

    for (int mois = 1; mois <= 12; ++mois) {
        auto ajouter = [&](int compte, int cat, const QString &type, qint64 montant, int jour, const QString &desc) {
            Transaction t;
            t.compteId = compte; t.categorieId = cat; t.type = type; t.montant = montant;
            t.date = QDate(annee, mois, qMin(jour, 28)); t.description = desc;
            return ajouterTransaction(t) >= 0;
        };
        if (!ajouter(mm, idSalaire, Ops::Revenu, 350000, 5, QStringLiteral("Salaire"))) return false;
        if (!ajouter(mm, idLogement, Ops::Depense, 80000, 1, QStringLiteral("Loyer"))) return false;
        if (!ajouter(pf, 0, Ops::Revenu, 45000, 6, QStringLiteral("Retrait Mobile Money"))) return false;
        if (mois % 3 == 0 && !ajouter(eps, 0, Ops::Revenu, 40000, 10, QStringLiteral("Virement epargne"))) return false;

        for (int i = 0; i < transactionsParMois; ++i) {
            const Cat &c = cats.at(int(rng.bounded(cats.size())));
            qint64 montant = c.min + qint64(rng.bounded(quint32(c.max - c.min)));
            // Un mois de depassement volontaire sur l'alimentation (pour la demo des alertes).
            if (mois == 7 && c.nom == QStringLiteral("Alimentation")) montant *= 2;
            const QString desc = c.libelles.at(int(rng.bounded(c.libelles.size())));
            if (!ajouter(listeComptes[rng.bounded(3)], ids.value(c.nom), Ops::Depense, montant,
                         1 + int(rng.bounded(28)), desc))
                return false;
        }
    }

    // --- Recurrences : aucune echeance passee pour ne pas dupliquer l'historique ---
    const QDate prochain = QDate::currentDate().addMonths(1);
    TransactionRecurrente loyer;
    loyer.libelle = QStringLiteral("Loyer"); loyer.compteId = mm; loyer.categorieId = idLogement;
    loyer.type = Ops::Depense; loyer.montant = 80000; loyer.frequence = Freq::Mensuelle;
    loyer.prochaineEcheance = QDate(prochain.year(), prochain.month(), 1);
    TransactionRecurrente tontine;
    tontine.libelle = QStringLiteral("Cotisation tontine"); tontine.compteId = pf; tontine.categorieId = 0;
    tontine.type = Ops::Depense; tontine.montant = 5000; tontine.frequence = Freq::Hebdomadaire;
    tontine.prochaineEcheance = QDate::currentDate().addDays(3);
    if (ajouterRecurrence(loyer) < 0 || ajouterRecurrence(tontine) < 0) return false;

    return tx.commit();
}

} // namespace Db
