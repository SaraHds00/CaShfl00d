#include "ImportExportService.h"

#include <QDateTime>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include <algorithm>
#include <cmath>

namespace {

typedef ImportExportService::ResultatImport ResultatImport;

const qint64 TAILLE_MAX = 20LL * 1024 * 1024;     // fichier refuse au-dela (protection)
const int LIGNES_MAX = 100000;                    // nombre maximal de transactions par fichier
const int ERREURS_AFFICHEES = 10;
const int LONGUEUR_NOM = 100;
const int LONGUEUR_DESCRIPTION = 1000;

const char* const ENTETE_CSV = "Date;Compte;Categorie;Type;Montant;Description";

// ---------------------------------------------------------------------------
//  Structures intermediaires (communes aux trois formats)
// ---------------------------------------------------------------------------
struct LigneTx {
    int numero = 0;                 // numero de ligne dans le fichier (messages d'erreur)
    QDate date;
    QString compte;
    QString categorie;              // vide = sans categorie
    TypeTransaction type = TypeTransaction::Depense;
    qint64 montant = 0;             // FCFA entiers
    QString description;
};

struct DefCompte {
    QString nom;
    TypeCompte type = TypeCompte::Autre;
    qint64 soldeInitial = 0;
};

struct DefCategorie {
    QString nom;
    QString couleur;
    qint64 plafond = 0;
};

struct Lot {
    QVector<LigneTx> transactions;
    QVector<DefCompte> comptes;
    QVector<DefCategorie> categories;
    QStringList erreurs;
    int erreursTotal = 0;

    void erreur(const QString& message)
    {
        ++erreursTotal;
        if (erreurs.size() < ERREURS_AFFICHEES) erreurs << message;
    }
};

// ---------------------------------------------------------------------------
//  Utilitaires de texte
// ---------------------------------------------------------------------------
QString normaliser(const QString& s)      // minuscules, sans accents (comparaison d'en-tetes et de types)
{
    const QString d = s.trimmed().toLower().normalized(QString::NormalizationForm_D);
    QString sortie;
    for (int i = 0; i < d.size(); ++i) {
        if (d.at(i).category() == QChar::Mark_NonSpacing) continue;
        sortie += d.at(i);
    }
    return sortie;
}

QString cle(const QString& nom) { return nom.trimmed().toLower(); }   // cle de comparaison des noms

QString nettoyer(const QString& s)        // pas de caracteres de controle (invalides en XML, genants ailleurs)
{
    QString t = s;
    for (int i = 0; i < t.size(); ++i) {
        const ushort c = t.at(i).unicode();
        if (c < 0x20 || c == 0x7F || c == 0xFFFE || c == 0xFFFF) t[i] = QLatin1Char(' ');
    }
    return t.trimmed();
}

// Protection contre l'"injection de formules" des tableurs : un texte qui commence par = + - @
// serait execute par Excel. A l'export on le precede d'une apostrophe, a l'import on la retire.
QString proteger(const QString& s)
{
    if (!s.isEmpty()) {
        const QChar c = s.at(0);
        if (c == QLatin1Char('=') || c == QLatin1Char('+') || c == QLatin1Char('-') || c == QLatin1Char('@')
            || c == QLatin1Char('\t') || c == QLatin1Char('\r'))
            return QLatin1Char('\'') + s;
    }
    return s;
}

QString deproteger(const QString& s)
{
    if (s.size() >= 2 && s.at(0) == QLatin1Char('\'')) {
        const QChar c = s.at(1);
        if (c == QLatin1Char('=') || c == QLatin1Char('+') || c == QLatin1Char('-') || c == QLatin1Char('@'))
            return s.mid(1);
    }
    return s;
}

bool typeDepuisTexte(const QString& texte, TypeTransaction* type)
{
    const QString n = normaliser(texte);
    if (n == QLatin1String("revenu") || n == QLatin1String("revenus") || n == QLatin1String("recette")
        || n == QLatin1String("entree") || n == QLatin1String("income")) {
        *type = TypeTransaction::Revenu;
        return true;
    }
    if (n == QLatin1String("depense") || n == QLatin1String("depenses") || n == QLatin1String("sortie")
        || n == QLatin1String("expense")) {
        *type = TypeTransaction::Depense;
        return true;
    }
    return false;
}

QString texteType(TypeTransaction t)
{
    return t == TypeTransaction::Revenu ? QStringLiteral("Revenu") : QStringLiteral("Depense");
}

TypeCompte typeCompteDepuisTexte(const QString& texte)
{
    const QString n = normaliser(texte);
    if (n.contains(QLatin1String("mobile")) || n.contains(QLatin1String("mtn"))) return TypeCompte::MtnMobileMoney;
    if (n.contains(QLatin1String("epargne"))) return TypeCompte::Epargne;
    if (n.contains(QLatin1String("portefeuille")) || n.contains(QLatin1String("espece"))) return TypeCompte::Portefeuille;
    if (n.contains(QLatin1String("banque"))) return TypeCompte::Banque;
    return TypeCompte::Autre;
}

QString texteTypeCompte(TypeCompte t)
{
    switch (t) {
    case TypeCompte::MtnMobileMoney: return QStringLiteral("MobileMoney");
    case TypeCompte::Epargne:        return QStringLiteral("Epargne");
    case TypeCompte::Portefeuille:   return QStringLiteral("Portefeuille");
    case TypeCompte::Banque:         return QStringLiteral("Banque");
    case TypeCompte::Autre:          return QStringLiteral("Autre");
    }
    return QStringLiteral("Autre");
}

bool dateDepuisTexte(const QString& texte, QDate* date)
{
    QString t = texte.trimmed();
    if (t.size() > 10 && t.at(10) == QLatin1Char('T')) t = t.left(10);      // date ISO avec heure
    static const char* const formats[] = { "yyyy-MM-dd", "dd/MM/yyyy", "dd-MM-yyyy", "yyyy/MM/dd" };
    for (size_t i = 0; i < sizeof(formats) / sizeof(formats[0]); ++i) {
        const QDate d = QDate::fromString(t, QString::fromLatin1(formats[i]));
        if (d.isValid() && d.year() >= 1900 && d.year() <= 2200) {
            *date = d;
            return true;
        }
    }
    return false;
}

// Montant : "14000", "14 000", "14000,50", "14000 FCFA"... Arrondi au franc, doit etre >= 1.
bool montantDepuisTexte(const QString& texte, qint64* montant, bool autoriserZero = false)
{
    QString t = texte;
    t.remove(QChar(0x00A0)).remove(QChar(0x202F)).remove(QChar(0x2009)).remove(QLatin1Char(' '));
    if (t.endsWith(QLatin1String("FCFA"), Qt::CaseInsensitive)) t.chop(4);
    else if (t.endsWith(QLatin1String("XOF"), Qt::CaseInsensitive)) t.chop(3);
    t.replace(QLatin1Char(','), QLatin1Char('.'));
    if (t.isEmpty() || t.count(QLatin1Char('.')) > 1) return false;
    bool ok = false;
    const double v = t.toDouble(&ok);
    if (!ok || !std::isfinite(v) || v < 0.0 || v > 1.0e12) return false;
    const qint64 arrondi = qRound64(v);
    if (arrondi < 1 && !autoriserZero) return false;
    *montant = arrondi;
    return true;
}

bool couleurValide(const QString& c)     // "#RRGGBB"
{
    if (c.size() != 7 || c.at(0) != QLatin1Char('#')) return false;
    for (int i = 1; i < 7; ++i) {
        const QChar ch = c.at(i).toLower();
        if (!((ch >= QLatin1Char('0') && ch <= QLatin1Char('9')) || (ch >= QLatin1Char('a') && ch <= QLatin1Char('f')))) return false;
    }
    return true;
}

QString texteJson(const QJsonValue& v)
{
    if (v.isString()) return v.toString();
    if (v.isDouble()) return QString::number(v.toDouble(), 'f', 2);
    return QString();
}

// Valide une ligne et l'ajoute au lot (ou enregistre l'erreur).
void ajouterLigne(Lot& lot, int numero, const QString& date, const QString& compte, const QString& categorie,
                  const QString& type, const QString& montant, const QString& description)
{
    const QString prefixe = QStringLiteral("Ligne %1 : ").arg(numero);
    LigneTx l;
    l.numero = numero;
    if (!dateDepuisTexte(date, &l.date)) {
        lot.erreur(prefixe + QStringLiteral("date invalide \u00ab %1 \u00bb (attendu : AAAA-MM-JJ ou JJ/MM/AAAA).").arg(date.left(30)));
        return;
    }
    l.compte = nettoyer(deproteger(compte));
    if (l.compte.isEmpty()) { lot.erreur(prefixe + QStringLiteral("le compte est vide.")); return; }
    if (l.compte.size() > LONGUEUR_NOM) { lot.erreur(prefixe + QStringLiteral("nom de compte trop long.")); return; }
    l.categorie = nettoyer(deproteger(categorie));
    if (l.categorie.size() > LONGUEUR_NOM) { lot.erreur(prefixe + QStringLiteral("nom de cat\u00e9gorie trop long.")); return; }
    if (!typeDepuisTexte(type, &l.type)) {
        lot.erreur(prefixe + QStringLiteral("type invalide \u00ab %1 \u00bb (attendu : Revenu ou Depense).").arg(type.left(30)));
        return;
    }
    if (!montantDepuisTexte(montant, &l.montant)) {
        lot.erreur(prefixe + QStringLiteral("montant invalide \u00ab %1 \u00bb (un nombre positif est attendu).").arg(montant.left(30)));
        return;
    }
    l.description = nettoyer(deproteger(description));
    if (l.description.size() > LONGUEUR_DESCRIPTION) { lot.erreur(prefixe + QStringLiteral("description trop longue.")); return; }
    lot.transactions.append(l);
}

QString texteDepuisOctets(const QByteArray& donnees)
{
    QString t = QString::fromUtf8(donnees);
    if (!t.isEmpty() && t.at(0) == QChar(0xFEFF)) t.remove(0, 1);     // BOM UTF-8
    return t;
}

// ---------------------------------------------------------------------------
//  CSV
// ---------------------------------------------------------------------------
struct TableauCsv {
    QVector<QStringList> lignes;
    QVector<int> numeros;           // numero de la ligne physique ou commence chaque enregistrement
    bool ok = true;
};

TableauCsv lireCsv(const QString& texte, QChar separateur)
{
    TableauCsv t;
    QStringList courant;
    QString champ;
    bool entreGuillemets = false;
    int ligne = 1;
    int debut = 1;
    for (int i = 0; i < texte.size(); ++i) {
        const QChar c = texte.at(i);
        if (entreGuillemets) {
            if (c == QLatin1Char('"')) {
                if (i + 1 < texte.size() && texte.at(i + 1) == QLatin1Char('"')) { champ += QLatin1Char('"'); ++i; }
                else entreGuillemets = false;
            } else {
                if (c == QLatin1Char('\n')) ++ligne;
                champ += c;
            }
        } else if (c == QLatin1Char('"') && champ.isEmpty()) {
            entreGuillemets = true;
        } else if (c == separateur) {
            courant << champ;
            champ.clear();
        } else if (c == QLatin1Char('\r')) {
            // ignore (fins de ligne Windows)
        } else if (c == QLatin1Char('\n')) {
            courant << champ;
            champ.clear();
            if (!(courant.size() == 1 && courant.first().trimmed().isEmpty())) {      // ligne vide ignoree
                t.lignes.append(courant);
                t.numeros.append(debut);
            }
            courant.clear();
            ++ligne;
            debut = ligne;
        } else {
            champ += c;
        }
    }
    if (entreGuillemets) { t.ok = false; return t; }
    if (!champ.isEmpty() || !courant.isEmpty()) {
        courant << champ;
        if (!(courant.size() == 1 && courant.first().trimmed().isEmpty())) {
            t.lignes.append(courant);
            t.numeros.append(debut);
        }
    }
    return t;
}

QString champCsv(const QString& valeur)
{
    QString v = valeur;
    const bool citer = v.contains(QLatin1Char(';')) || v.contains(QLatin1Char('"')) || v.contains(QLatin1Char('\n'))
                       || v.contains(QLatin1Char('\r')) || v.startsWith(QLatin1Char(' ')) || v.endsWith(QLatin1Char(' '));
    if (!citer) return v;
    v.replace(QLatin1Char('"'), QLatin1String("\"\""));
    return QLatin1Char('"') + v + QLatin1Char('"');
}

void lireTransactionsCsv(const QByteArray& donnees, Lot& lot)
{
    const QString texte = texteDepuisOctets(donnees);
    const int finEntete = texte.indexOf(QLatin1Char('\n'));
    const QString premiere = finEntete < 0 ? texte : texte.left(finEntete);
    const QChar separateur = (premiere.count(QLatin1Char(',')) > premiere.count(QLatin1Char(';'))) ? QLatin1Char(',')
                                                                                                    : QLatin1Char(';');
    const TableauCsv t = lireCsv(texte, separateur);
    if (!t.ok) { lot.erreur(QStringLiteral("Fichier CSV invalide : un guillemet n'est pas referm\u00e9.")); return; }
    if (t.lignes.isEmpty()) { lot.erreur(QStringLiteral("Le fichier CSV est vide.")); return; }

    int iDate = -1, iCompte = -1, iCategorie = -1, iType = -1, iMontant = -1, iDescription = -1;
    const QStringList& entete = t.lignes.first();
    for (int i = 0; i < entete.size(); ++i) {
        const QString n = normaliser(entete.at(i));
        if (n == QLatin1String("date")) iDate = i;
        else if (n == QLatin1String("compte")) iCompte = i;
        else if (n == QLatin1String("categorie")) iCategorie = i;
        else if (n == QLatin1String("type")) iType = i;
        else if (n == QLatin1String("montant")) iMontant = i;
        else if (n == QLatin1String("description")) iDescription = i;
    }
    if (iDate < 0 || iCompte < 0 || iType < 0 || iMontant < 0) {
        lot.erreur(QStringLiteral("En-t\u00eate invalide : colonnes attendues \u00ab %1 \u00bb (s\u00e9parateur point-virgule).")
                       .arg(QString::fromLatin1(ENTETE_CSV)));
        return;
    }
    if (t.lignes.size() - 1 > LIGNES_MAX) {
        lot.erreur(QStringLiteral("Fichier trop volumineux (plus de %1 lignes).").arg(LIGNES_MAX));
        return;
    }
    for (int r = 1; r < t.lignes.size(); ++r) {
        const QStringList& f = t.lignes.at(r);
        const int numero = t.numeros.at(r);
        if (f.size() > entete.size()) {
            lot.erreur(QStringLiteral("Ligne %1 : trop de colonnes (un point-virgule dans la description ? mettez-la entre guillemets).")
                           .arg(numero));
            continue;
        }
        auto champ = [&f](int i) { return (i >= 0 && i < f.size()) ? f.at(i) : QString(); };
        ajouterLigne(lot, numero, champ(iDate), champ(iCompte), champ(iCategorie), champ(iType), champ(iMontant),
                     champ(iDescription));
    }
}

// ---------------------------------------------------------------------------
//  JSON
// ---------------------------------------------------------------------------
void lireTransactionsJson(const QByteArray& donnees, Lot& lot)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(donnees, &pe);
    if (pe.error != QJsonParseError::NoError) {
        lot.erreur(QStringLiteral("JSON invalide : %1 (position %2).").arg(pe.errorString()).arg(pe.offset));
        return;
    }
    QJsonArray tx, comptes, categories;
    if (doc.isArray()) {
        tx = doc.array();                                    // simple tableau de transactions
    } else if (doc.isObject()) {
        const QJsonObject racine = doc.object();
        tx = racine.value(QStringLiteral("transactions")).toArray();
        comptes = racine.value(QStringLiteral("comptes")).toArray();
        categories = racine.value(QStringLiteral("categories")).toArray();
    } else {
        lot.erreur(QStringLiteral("JSON invalide : un objet ou un tableau est attendu."));
        return;
    }
    if (tx.size() > LIGNES_MAX) {
        lot.erreur(QStringLiteral("Fichier trop volumineux (plus de %1 transactions).").arg(LIGNES_MAX));
        return;
    }
    for (int i = 0; i < comptes.size(); ++i) {
        const QJsonObject o = comptes.at(i).toObject();
        DefCompte c;
        c.nom = nettoyer(texteJson(o.value(QStringLiteral("nom"))));
        if (c.nom.isEmpty() || c.nom.size() > LONGUEUR_NOM) {
            lot.erreur(QStringLiteral("Compte n\u00b0%1 : nom manquant ou trop long.").arg(i + 1));
            continue;
        }
        c.type = typeCompteDepuisTexte(texteJson(o.value(QStringLiteral("type"))));
        montantDepuisTexte(texteJson(o.value(QStringLiteral("soldeInitial"))), &c.soldeInitial, true);
        lot.comptes.append(c);
    }
    for (int i = 0; i < categories.size(); ++i) {
        const QJsonObject o = categories.at(i).toObject();
        DefCategorie c;
        c.nom = nettoyer(texteJson(o.value(QStringLiteral("nom"))));
        if (c.nom.isEmpty() || c.nom.size() > LONGUEUR_NOM) {
            lot.erreur(QStringLiteral("Cat\u00e9gorie n\u00b0%1 : nom manquant ou trop long.").arg(i + 1));
            continue;
        }
        c.couleur = texteJson(o.value(QStringLiteral("couleur")));
        montantDepuisTexte(texteJson(o.value(QStringLiteral("plafondMensuel"))), &c.plafond, true);
        lot.categories.append(c);
    }
    for (int i = 0; i < tx.size(); ++i) {
        const QJsonObject o = tx.at(i).toObject();
        ajouterLigne(lot, i + 1, texteJson(o.value(QStringLiteral("date"))), texteJson(o.value(QStringLiteral("compte"))),
                     texteJson(o.value(QStringLiteral("categorie"))), texteJson(o.value(QStringLiteral("type"))),
                     texteJson(o.value(QStringLiteral("montant"))), texteJson(o.value(QStringLiteral("description"))));
    }
}

// ---------------------------------------------------------------------------
//  XML
// ---------------------------------------------------------------------------
void lireTransactionsXml(const QByteArray& donnees, Lot& lot)
{
    QXmlStreamReader r(donnees);
    QString section;
    int nbTransactions = 0;
    bool racineVue = false;
    while (!r.atEnd()) {
        r.readNext();
        if (r.isDTD()) {                                   // pas de DTD : protection contre les entites malveillantes
            lot.erreur(QStringLiteral("XML refus\u00e9 : les d\u00e9clarations DTD ne sont pas autoris\u00e9es."));
            return;
        }
        if (r.isStartElement()) {
            const QString nom = r.name().toString();
            if (!racineVue) {
                racineVue = true;
                if (nom != QLatin1String("cashfl00d")) {
                    lot.erreur(QStringLiteral("XML invalide : l'\u00e9l\u00e9ment racine doit s'appeler \u00ab cashfl00d \u00bb."));
                    return;
                }
                continue;
            }
            if (nom == QLatin1String("comptes") || nom == QLatin1String("categories") || nom == QLatin1String("transactions")) {
                section = nom;
            } else if (section == QLatin1String("comptes") && nom == QLatin1String("compte")) {
                DefCompte c;
                c.nom = nettoyer(r.attributes().value(QStringLiteral("nom")).toString());
                if (c.nom.isEmpty() || c.nom.size() > LONGUEUR_NOM) {
                    lot.erreur(QStringLiteral("Compte : nom manquant ou trop long."));
                } else {
                    c.type = typeCompteDepuisTexte(r.attributes().value(QStringLiteral("type")).toString());
                    montantDepuisTexte(r.attributes().value(QStringLiteral("soldeInitial")).toString(), &c.soldeInitial, true);
                    lot.comptes.append(c);
                }
            } else if (section == QLatin1String("categories") && nom == QLatin1String("categorie")) {
                DefCategorie c;
                c.nom = nettoyer(r.attributes().value(QStringLiteral("nom")).toString());
                if (c.nom.isEmpty() || c.nom.size() > LONGUEUR_NOM) {
                    lot.erreur(QStringLiteral("Cat\u00e9gorie : nom manquant ou trop long."));
                } else {
                    c.couleur = r.attributes().value(QStringLiteral("couleur")).toString();
                    montantDepuisTexte(r.attributes().value(QStringLiteral("plafondMensuel")).toString(), &c.plafond, true);
                    lot.categories.append(c);
                }
            } else if (section == QLatin1String("transactions") && nom == QLatin1String("transaction")) {
                ++nbTransactions;
                if (nbTransactions > LIGNES_MAX) {
                    lot.erreur(QStringLiteral("Fichier trop volumineux (plus de %1 transactions).").arg(LIGNES_MAX));
                    return;
                }
                QHash<QString, QString> champs;
                while (!r.atEnd()) {
                    r.readNext();
                    if (r.isEndElement() && r.name() == QLatin1String("transaction")) break;
                    if (r.isStartElement()) champs.insert(r.name().toString(), r.readElementText());
                }
                ajouterLigne(lot, nbTransactions, champs.value(QStringLiteral("date")), champs.value(QStringLiteral("compte")),
                             champs.value(QStringLiteral("categorie")), champs.value(QStringLiteral("type")),
                             champs.value(QStringLiteral("montant")), champs.value(QStringLiteral("description")));
            }
        } else if (r.isEndElement()) {
            const QString nom = r.name().toString();
            if (nom == QLatin1String("comptes") || nom == QLatin1String("categories") || nom == QLatin1String("transactions"))
                section.clear();
        }
    }
    if (r.hasError()) {
        lot.erreur(QStringLiteral("XML invalide : %1 (ligne %2).").arg(r.errorString()).arg(r.lineNumber()));
    } else if (!racineVue) {
        lot.erreur(QStringLiteral("Le fichier XML est vide."));
    }
}

// ---------------------------------------------------------------------------
//  Cle de detection des doublons
// ---------------------------------------------------------------------------
QString cleDoublon(const QDate& date, const QString& compte, const QString& categorie, TypeTransaction type,
                   qint64 montant, const QString& description)
{
    const QChar sep(0x1F);
    return date.toString(Qt::ISODate) + sep + cle(compte) + sep + cle(categorie) + sep + texteType(type) + sep
           + QString::number(montant) + sep + nettoyer(description);      // meme normalisation qu'a l'export
}

QString messageSucces(const ResultatImport& r)
{
    QString m = QStringLiteral("Import termin\u00e9 : %1 transaction(s) import\u00e9e(s)").arg(r.transactionsImportees);
    if (r.doublonsIgnores > 0) m += QStringLiteral(", %1 doublon(s) ignor\u00e9(s)").arg(r.doublonsIgnores);
    if (r.comptesCrees > 0) m += QStringLiteral(", %1 compte(s) cr\u00e9\u00e9(s)").arg(r.comptesCrees);
    if (r.categoriesCreees > 0) m += QStringLiteral(", %1 cat\u00e9gorie(s) cr\u00e9\u00e9e(s)").arg(r.categoriesCreees);
    return m + QLatin1Char('.');
}

} // namespace

// ============================================================================
//  API publique
// ============================================================================
ImportExportService::ImportExportService(FinanceController* controleur) : m_ctrl(controleur) {}

bool ImportExportService::formatDepuisChemin(const QString& chemin, Format* format)
{
    const QString c = chemin.toLower();
    if (c.endsWith(QLatin1String(".csv"))) { *format = Format::Csv; return true; }
    if (c.endsWith(QLatin1String(".json"))) { *format = Format::Json; return true; }
    if (c.endsWith(QLatin1String(".xml"))) { *format = Format::Xml; return true; }
    return false;
}

QString ImportExportService::extension(Format f)
{
    switch (f) {
    case Format::Csv:  return QStringLiteral("csv");
    case Format::Json: return QStringLiteral("json");
    case Format::Xml:  return QStringLiteral("xml");
    }
    return QString();
}

QString ImportExportService::nomFormat(Format f) { return extension(f).toUpper(); }

// ---------------------------------------------------------------------------
//  Export
// ---------------------------------------------------------------------------
QByteArray ImportExportService::exporterVersOctets(Format format) const
{
    QVector<Transaction> tx = m_ctrl->getTransactions();
    std::sort(tx.begin(), tx.end(), [](const Transaction& a, const Transaction& b) {
        if (a.date != b.date) return a.date < b.date;
        return a.id < b.id;
    });
    const QVector<Compte> comptes = m_ctrl->getComptes();
    const QVector<CategorieBudget> categories = m_ctrl->getCategories();
    const QString horodatage = QDateTime::currentDateTime().toString(Qt::ISODate);

    if (format == Format::Csv) {
        QString s;
        s += QString::fromLatin1(ENTETE_CSV) + QLatin1String("\r\n");
        for (int i = 0; i < tx.size(); ++i) {
            const Transaction& t = tx.at(i);
            s += t.date.toString(Qt::ISODate) + QLatin1Char(';')
                 + champCsv(proteger(nettoyer(t.compteNom))) + QLatin1Char(';')
                 + champCsv(proteger(nettoyer(t.categorieNom))) + QLatin1Char(';')
                 + texteType(t.type) + QLatin1Char(';')
                 + QString::number(qRound64(t.montant)) + QLatin1Char(';')
                 + champCsv(proteger(nettoyer(t.description))) + QLatin1String("\r\n");
        }
        return QByteArray("\xEF\xBB\xBF") + s.toUtf8();        // BOM : Excel ouvre ainsi l'UTF-8 correctement
    }

    if (format == Format::Json) {
        QJsonArray ja, jc, jt;
        for (int i = 0; i < comptes.size(); ++i) {
            QJsonObject o;
            o.insert(QStringLiteral("nom"), nettoyer(comptes.at(i).nom));
            o.insert(QStringLiteral("type"), texteTypeCompte(comptes.at(i).type));
            o.insert(QStringLiteral("soldeInitial"), static_cast<qint64>(qRound64(comptes.at(i).soldeInitial)));
            ja.append(o);
        }
        for (int i = 0; i < categories.size(); ++i) {
            QJsonObject o;
            o.insert(QStringLiteral("nom"), nettoyer(categories.at(i).nom));
            o.insert(QStringLiteral("couleur"), categories.at(i).codeCouleur);
            o.insert(QStringLiteral("plafondMensuel"), static_cast<qint64>(qRound64(categories.at(i).plafondMensuel)));
            jc.append(o);
        }
        for (int i = 0; i < tx.size(); ++i) {
            const Transaction& t = tx.at(i);
            QJsonObject o;
            o.insert(QStringLiteral("date"), t.date.toString(Qt::ISODate));
            o.insert(QStringLiteral("compte"), nettoyer(t.compteNom));
            o.insert(QStringLiteral("categorie"), nettoyer(t.categorieNom));
            o.insert(QStringLiteral("type"), texteType(t.type));
            o.insert(QStringLiteral("montant"), static_cast<qint64>(qRound64(t.montant)));
            o.insert(QStringLiteral("description"), nettoyer(t.description));
            jt.append(o);
        }
        QJsonObject racine;
        racine.insert(QStringLiteral("application"), QStringLiteral("Ca$hfl00d"));
        racine.insert(QStringLiteral("version"), 1);
        racine.insert(QStringLiteral("exporteLe"), horodatage);
        racine.insert(QStringLiteral("comptes"), ja);
        racine.insert(QStringLiteral("categories"), jc);
        racine.insert(QStringLiteral("transactions"), jt);
        return QJsonDocument(racine).toJson(QJsonDocument::Indented);
    }

    QByteArray octets;
    QXmlStreamWriter w(&octets);
    w.setAutoFormatting(true);
    w.setAutoFormattingIndent(2);
    w.writeStartDocument();
    w.writeStartElement(QStringLiteral("cashfl00d"));
    w.writeAttribute(QStringLiteral("version"), QStringLiteral("1"));
    w.writeAttribute(QStringLiteral("exporteLe"), horodatage);
    w.writeStartElement(QStringLiteral("comptes"));
    for (int i = 0; i < comptes.size(); ++i) {
        w.writeEmptyElement(QStringLiteral("compte"));
        w.writeAttribute(QStringLiteral("nom"), nettoyer(comptes.at(i).nom));
        w.writeAttribute(QStringLiteral("type"), texteTypeCompte(comptes.at(i).type));
        w.writeAttribute(QStringLiteral("soldeInitial"), QString::number(qRound64(comptes.at(i).soldeInitial)));
    }
    w.writeEndElement();
    w.writeStartElement(QStringLiteral("categories"));
    for (int i = 0; i < categories.size(); ++i) {
        w.writeEmptyElement(QStringLiteral("categorie"));
        w.writeAttribute(QStringLiteral("nom"), nettoyer(categories.at(i).nom));
        w.writeAttribute(QStringLiteral("couleur"), categories.at(i).codeCouleur);
        w.writeAttribute(QStringLiteral("plafondMensuel"), QString::number(qRound64(categories.at(i).plafondMensuel)));
    }
    w.writeEndElement();
    w.writeStartElement(QStringLiteral("transactions"));
    for (int i = 0; i < tx.size(); ++i) {
        const Transaction& t = tx.at(i);
        w.writeStartElement(QStringLiteral("transaction"));
        w.writeTextElement(QStringLiteral("date"), t.date.toString(Qt::ISODate));
        w.writeTextElement(QStringLiteral("compte"), nettoyer(t.compteNom));
        w.writeTextElement(QStringLiteral("categorie"), nettoyer(t.categorieNom));
        w.writeTextElement(QStringLiteral("type"), texteType(t.type));
        w.writeTextElement(QStringLiteral("montant"), QString::number(qRound64(t.montant)));
        w.writeTextElement(QStringLiteral("description"), nettoyer(t.description));
        w.writeEndElement();
    }
    w.writeEndElement();
    w.writeEndElement();
    w.writeEndDocument();
    return octets;
}

bool ImportExportService::exporter(const QString& chemin, Format format, QString* messageErreur) const
{
    QSaveFile f(chemin);                                   // ecriture atomique : jamais de fichier a moitie ecrit
    if (!f.open(QIODevice::WriteOnly)) {
        if (messageErreur) *messageErreur = QStringLiteral("Impossible d'\u00e9crire le fichier : %1").arg(f.errorString());
        return false;
    }
    const QByteArray octets = exporterVersOctets(format);
    if (f.write(octets) != octets.size() || !f.commit()) {
        if (messageErreur) *messageErreur = QStringLiteral("\u00c9chec de l'\u00e9criture : %1").arg(f.errorString());
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
//  Import
// ---------------------------------------------------------------------------
ImportExportService::ResultatImport ImportExportService::importer(const QString& chemin, Format format)
{
    ResultatImport r;
    QFile f(chemin);
    if (!f.open(QIODevice::ReadOnly)) {
        r.message = QStringLiteral("Impossible d'ouvrir le fichier : %1").arg(f.errorString());
        return r;
    }
    if (f.size() > TAILLE_MAX) {
        r.message = QStringLiteral("Fichier trop volumineux (maximum %1 Mo).").arg(TAILLE_MAX / (1024 * 1024));
        return r;
    }
    return importerDepuisOctets(f.readAll(), format);
}

ImportExportService::ResultatImport ImportExportService::importerDepuisOctets(const QByteArray& donnees, Format format)
{
    ResultatImport r;
    if (donnees.size() > TAILLE_MAX) {
        r.message = QStringLiteral("Fichier trop volumineux (maximum %1 Mo).").arg(TAILLE_MAX / (1024 * 1024));
        return r;
    }

    // 1) Lecture et verification COMPLETES : on n'ecrit rien tant que tout n'est pas valide.
    Lot lot;
    if (format == Format::Csv) lireTransactionsCsv(donnees, lot);
    else if (format == Format::Json) lireTransactionsJson(donnees, lot);
    else lireTransactionsXml(donnees, lot);

    r.erreursTotal = lot.erreursTotal;
    r.erreurs = lot.erreurs;
    if (lot.erreursTotal > 0) {
        r.message = QStringLiteral("Import annul\u00e9 : %1 erreur(s) dans le fichier, aucune donn\u00e9e n'a \u00e9t\u00e9 modifi\u00e9e.")
                        .arg(lot.erreursTotal);
        return r;
    }
    if (lot.transactions.isEmpty() && lot.comptes.isEmpty() && lot.categories.isEmpty()) {
        r.message = QStringLiteral("Le fichier ne contient aucune donn\u00e9e \u00e0 importer.");
        return r;
    }

    // 2) Etat actuel : comptes, categories et transactions existants (pour les doublons).
    QHash<QString, int> idComptes, idCategories, existantes;
    const QVector<Compte> comptesExistants = m_ctrl->getComptes();
    for (int i = 0; i < comptesExistants.size(); ++i) idComptes.insert(cle(comptesExistants.at(i).nom), comptesExistants.at(i).id);
    const QVector<CategorieBudget> categoriesExistantes = m_ctrl->getCategories();
    for (int i = 0; i < categoriesExistantes.size(); ++i)
        idCategories.insert(cle(categoriesExistantes.at(i).nom), categoriesExistantes.at(i).id);
    const QVector<Transaction> txExistantes = m_ctrl->getTransactions();
    for (int i = 0; i < txExistantes.size(); ++i) {
        const Transaction& t = txExistantes.at(i);
        existantes[cleDoublon(t.date, t.compteNom, t.categorieNom, t.type, qRound64(t.montant), t.description)] += 1;
    }

    // 3) Ecriture : UNE transaction SQL, et un seul rafraichissement de l'interface a la fin.
    static const char* const COULEURS[] = { "#2563eb", "#10b981", "#f59e0b", "#8b5cf6", "#ef4444", "#14b8a6" };
    bool reussi = false;
    {
        QSignalBlocker bloqueur(m_ctrl);
        if (!m_ctrl->commencerLot()) {
            r.message = QStringLiteral("Impossible de d\u00e9marrer l'import : %1").arg(m_ctrl->derniereErreur());
            return r;
        }

        auto assurerCompte = [&](const QString& nom, TypeCompte type, qint64 solde) -> bool {
            if (idComptes.contains(cle(nom))) return true;
            Compte c;
            c.nom = nom;
            c.type = type;
            c.soldeInitial = static_cast<double>(solde);
            const int id = m_ctrl->ajouterCompte(c);
            if (id <= 0) return false;
            idComptes.insert(cle(nom), id);
            ++r.comptesCrees;
            return true;
        };
        auto assurerCategorie = [&](const QString& nom, const QString& couleur, qint64 plafond) -> bool {
            if (nom.isEmpty() || idCategories.contains(cle(nom))) return true;
            CategorieBudget c;
            c.nom = nom;
            c.codeCouleur = couleurValide(couleur) ? couleur
                                                   : QString::fromLatin1(COULEURS[r.categoriesCreees % 6]);
            c.plafondMensuel = static_cast<double>(plafond);
            const int id = m_ctrl->ajouterCategorie(c);
            if (id <= 0) return false;
            idCategories.insert(cle(nom), id);
            ++r.categoriesCreees;
            return true;
        };

        bool ok = true;
        for (int i = 0; ok && i < lot.comptes.size(); ++i)
            ok = assurerCompte(lot.comptes.at(i).nom, lot.comptes.at(i).type, lot.comptes.at(i).soldeInitial);
        for (int i = 0; ok && i < lot.categories.size(); ++i)
            ok = assurerCategorie(lot.categories.at(i).nom, lot.categories.at(i).couleur, lot.categories.at(i).plafond);
        if (!ok) r.message = QStringLiteral("Import annul\u00e9 : %1").arg(m_ctrl->derniereErreur());

        for (int i = 0; ok && i < lot.transactions.size(); ++i) {
            const LigneTx& l = lot.transactions.at(i);
            const QString k = cleDoublon(l.date, l.compte, l.categorie, l.type, l.montant, l.description);
            if (existantes.value(k, 0) > 0) {              // deja present : on l'ignore
                existantes[k] -= 1;
                ++r.doublonsIgnores;
                continue;
            }
            if (!assurerCompte(l.compte, TypeCompte::Autre, 0) || !assurerCategorie(l.categorie, QString(), 0)) {
                r.message = QStringLiteral("Import annul\u00e9 (ligne %1) : %2").arg(l.numero).arg(m_ctrl->derniereErreur());
                ok = false;
                break;
            }
            Transaction t;
            t.compteId = idComptes.value(cle(l.compte));
            t.categorieId = l.categorie.isEmpty() ? 0 : idCategories.value(cle(l.categorie));
            t.type = l.type;
            t.montant = static_cast<double>(l.montant);
            t.date = l.date;
            t.description = l.description;
            QString erreur;
            if (!m_ctrl->ajouterTransaction(t, &erreur)) {
                r.message = QStringLiteral("Import annul\u00e9 (ligne %1) : %2").arg(l.numero).arg(erreur);
                ok = false;
                break;
            }
            ++r.transactionsImportees;
        }

        if (ok) {
            reussi = m_ctrl->validerLot();                 // false : la base a deja tout annule
            if (!reussi) r.message = QStringLiteral("Import annul\u00e9 : la validation a \u00e9chou\u00e9 (%1).").arg(m_ctrl->derniereErreur());
        } else {
            m_ctrl->annulerLot();
        }
    }                                                      // les signaux du controleur sont reactives ici

    if (!reussi) {
        r.transactionsImportees = 0;
        r.doublonsIgnores = 0;
        r.comptesCrees = 0;
        r.categoriesCreees = 0;
        return r;
    }
    r.succes = true;
    r.message = messageSucces(r);
    emit m_ctrl->donneesActualisees();                     // un seul rafraichissement pour tout le lot
    return r;
}
