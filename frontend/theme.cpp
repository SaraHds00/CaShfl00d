#include "theme.h"

#include <QColor>
#include <QCoreApplication>
#include <QSettings>

namespace {

bool s_sombre = false;

struct Palette {
    const char* fond;        // fond des pages
    const char* carte;       // cartes, tableaux, barres
    const char* bordure;
    const char* texte;
    const char* doux;        // texte secondaire
    const char* lateral;     // barre laterale
    const char* survol;
    const char* champ;       // champs de saisie
    const char* bordureChamp;
    const char* piste;       // fond des barres de progression
    const char* patrimoine;  // carte "Patrimoine total"
    const char* badgeFond;
    const char* badgeTexte;
    const char* vert;
    const char* rouge;
    const char* orange;
    const char* bleu;
};

const Palette CLAIR = {
    "#f9fafb", "#ffffff", "#e5e7eb", "#111827", "#6b7280", "#f3f4f6", "#e5e7eb", "#ffffff", "#d1d5db",
    "#e5e7eb", "#111827", "#dbeafe", "#1d4ed8", "#059669", "#dc2626", "#d97706", "#2563eb"
};

const Palette SOMBRE = {
    "#0f172a", "#172033", "#27344b", "#f1f5f9", "#94a3b8", "#111a2e", "#1f2b42", "#1e293b", "#334155",
    "#2b3648", "#0b2a22", "#1e3a8a", "#bfdbfe", "#34d399", "#f87171", "#fbbf24", "#60a5fa"
};

QString melange(const QColor& a, const QColor& b, double partB)
{
    const int r = qRound(a.red()   * (1.0 - partB) + b.red()   * partB);
    const int g = qRound(a.green() * (1.0 - partB) + b.green() * partB);
    const int bl = qRound(a.blue() * (1.0 - partB) + b.blue()  * partB);
    return QColor(r, g, bl).name();
}

const Palette& palette(bool sombre) { return sombre ? SOMBRE : CLAIR; }

} // namespace

QString Theme::accentParDefaut() { return QStringLiteral("#059669"); }
bool Theme::estSombre() { return s_sombre; }

QString Theme::vert()      { return QString::fromLatin1(palette(s_sombre).vert); }
QString Theme::rouge()     { return QString::fromLatin1(palette(s_sombre).rouge); }
QString Theme::orange()    { return QString::fromLatin1(palette(s_sombre).orange); }
QString Theme::bleu()      { return QString::fromLatin1(palette(s_sombre).bleu); }
QString Theme::gris()      { return QString::fromLatin1(palette(s_sombre).doux); }
QString Theme::texteFort() { return QString::fromLatin1(palette(s_sombre).texte); }

Theme::Reglages Theme::charger()
{
    Reglages r;
    if (QCoreApplication::organizationName().isEmpty()) return r;     // tests : rien a lire
    QSettings s;
    r.sombre = s.value(QStringLiteral("apparence/sombre"), false).toBool();
    const QString accent = s.value(QStringLiteral("apparence/accent")).toString();
    if (QColor(accent).isValid()) r.accent = QColor(accent).name();
    return r;
}

void Theme::enregistrer(bool sombre, const QString& accent)
{
    if (QCoreApplication::organizationName().isEmpty()) return;
    QSettings s;
    s.setValue(QStringLiteral("apparence/sombre"), sombre);
    s.setValue(QStringLiteral("apparence/accent"), accent);
}

QString Theme::feuilleDeStyle(bool sombre, const QString& accentDemande)
{
    s_sombre = sombre;
    const Palette& p = palette(sombre);
    const QColor accent(QColor(accentDemande).isValid() ? accentDemande : accentParDefaut());

    const QColor fond(QString::fromLatin1(p.fond));
    const QString accentFonce = accent.darker(115).name();
    const QString accentTexte = sombre ? accent.lighter(135).name() : accent.name();     // liens et titres colores
    const QString accentPale  = sombre ? melange(accent, fond, 0.80) : melange(accent, QColor(Qt::white), 0.90);
    const QString surAccent   = (accent.lightness() > 170) ? QStringLiteral("#111827") : QStringLiteral("#ffffff");

    QString css = QStringLiteral(R"CSS(
QMainWindow, QDialog, QStackedWidget, QScrollArea, QScrollArea > QWidget > QWidget { background: @fond@; }
QLabel { color: @texte@; }
QCheckBox, QRadioButton { color: @texte@; }
QLabel#titrePage { font-size: 22px; font-weight: bold; }
QLabel#sousTitre { color: @doux@; }
QLabel#titreCarte { font-size: 14px; font-weight: bold; }
QLabel#titreKpi { color: @doux@; font-size: 11px; font-weight: bold; }
QLabel#valeurKpi { font-size: 22px; font-weight: bold; }
QLabel#noteKpi { color: @doux@; font-size: 12px; }
QLabel[ton="ok"], QLabel#valeurKpi[ton="ok"], QLabel#noteKpi[ton="ok"], QWidget#barreLaterale QLabel#soldeCompte[ton="ok"] { color: @vert@; }
QLabel[ton="negatif"], QLabel[ton="depense"], QLabel#valeurKpi[ton="negatif"], QLabel#valeurKpi[ton="depense"], QWidget#barreLaterale QLabel#soldeCompte[ton="negatif"] { color: @rouge@; }
QLabel[ton="revenu"], QLabel#valeurKpi[ton="revenu"] { color: @bleu@; }
QLabel[ton="alerte"], QLabel#valeurKpi[ton="alerte"] { color: @orange@; }
QFrame#carte { background: @carte@; border: 1px solid @bordure@; border-radius: 10px; }

QMenuBar { background: @carte@; border-bottom: 1px solid @bordure@; color: @texte@; }
QMenuBar::item { padding: 5px 10px; background: transparent; }
QMenuBar::item:selected { background: @accentPale@; color: @accentTexte@; }
QMenu { background: @carte@; border: 1px solid @bordure@; color: @texte@; }
QMenu::item { padding: 6px 24px; }
QMenu::item:selected { background: @accentPale@; color: @accentTexte@; }
QMenu::separator { height: 1px; background: @bordure@; margin: 4px 8px; }

QWidget#barreLaterale { background: @lateral@; border-right: 1px solid @bordure@; }
QWidget#barreLaterale QLabel { color: @texte@; background: transparent; }
QWidget#barreLaterale QLabel#titreSection { color: @doux@; font-size: 11px; font-weight: bold; }
QListWidget#menu { background: transparent; border: none; outline: 0; }
QListWidget#menu::item { background: transparent; border: none; }
QListWidget#menu::item:selected { background: transparent; }
QListWidget#listeComptes { background: transparent; border: none; outline: 0; }
QListWidget#listeComptes::item { background: transparent; }
QWidget#navItem[actif="true"] { background: @accent@; border-radius: 8px; }
QWidget#navItem[actif="false"]:hover { background: @survol@; border-radius: 8px; }
QLabel#navTexte { color: @texte@; font-size: 13px; }
QLabel#navTexte[actif="true"] { color: @surAccent@; font-weight: bold; }
QLabel#badgeBonus { background: @badgeFond@; color: @badgeTexte@; border-radius: 7px; padding: 1px 7px; font-size: 10px; }
QFrame#carteCompte { background: @carte@; border: 1px solid @bordure@; border-radius: 8px; }
QLabel#nomCompte { font-size: 11px; font-weight: bold; }
QWidget#barreLaterale QLabel#typeCompte { color: @doux@; font-size: 10px; }
QLabel#soldeCompte { font-size: 11px; font-weight: bold; }
QFrame#patrimoine { background: @patrimoine@; border-radius: 10px; }
QWidget#barreLaterale QFrame#patrimoine QLabel#titreSection { color: #d1d5db; }
QWidget#barreLaterale QLabel#valeurPatrimoine { font-size: 20px; font-weight: bold; color: #34d399; }

QToolBar { background: @carte@; border-bottom: 1px solid @bordure@; spacing: 8px; padding: 6px; }
QLabel#etiquetteBase { color: @doux@; font-family: Consolas, "Courier New", monospace; font-size: 12px; }
QPushButton { background: @champ@; border: 1px solid @bordureChamp@; border-radius: 6px; padding: 6px 12px; color: @texte@; }
QPushButton:hover { background: @survol@; }
QPushButton:disabled { color: @doux@; }
QPushButton#primaire { background: @accent@; border-color: @accent@; color: @surAccent@; font-weight: bold; }
QPushButton#primaire:hover { background: @accentFonce@; border-color: @accentFonce@; }
QPushButton#danger { background: transparent; border-color: @rouge@; color: @rouge@; }
QPushButton#danger:hover { background: @survol@; }
QPushButton#petit { padding: 3px 8px; }
QPushButton#lien { background: transparent; border: none; color: @accentTexte@; font-weight: bold; padding: 2px 4px; }
QPushButton#lien:hover { color: @accentFonce@; text-decoration: underline; }
QTableWidget { background: @carte@; border: 1px solid @bordure@; border-radius: 8px;
               gridline-color: @bordure@; alternate-background-color: @fond@; color: @texte@; }
QTableWidget#tableApercu { border: none; alternate-background-color: @carte@; }
QTableWidget::item:selected { background: @accentPale@; color: @texte@; }
QHeaderView::section { background: @carte@; color: @doux@; border: none; border-bottom: 1px solid @bordure@; padding: 6px; font-weight: bold; }
QLineEdit, QComboBox, QDateEdit, QSpinBox, QDoubleSpinBox { background: @champ@; border: 1px solid @bordureChamp@; border-radius: 6px; padding: 5px 8px; color: @texte@; }
QComboBox QAbstractItemView { background: @carte@; color: @texte@; selection-background-color: @accent@; selection-color: @surAccent@; border: 1px solid @bordure@; }
QProgressBar { border: none; border-radius: 4px; background: @piste@; }
QScrollBar:vertical { background: transparent; width: 10px; }
QScrollBar::handle:vertical { background: @bordureChamp@; border-radius: 5px; min-height: 24px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QStatusBar { background: @carte@; color: @texte@; border-top: 1px solid @bordure@; }
QStatusBar QLabel { color: @texte@; }
QLabel#etiquetteGroupe { color: @doux@; font-family: Consolas, "Courier New", monospace; font-size: 12px; }
QGroupBox { background: @carte@; border: 1px solid @bordure@; border-radius: 10px; margin-top: 14px; padding: 14px; font-weight: bold; color: @texte@; }
QGroupBox::title { subcontrol-origin: margin; left: 14px; padding: 0 6px; color: @texte@; }
QTextBrowser { background: @carte@; color: @texte@; border: 1px solid @bordure@; border-radius: 8px; padding: 8px; }
QToolTip { background: @carte@; color: @texte@; border: 1px solid @bordure@; }
)CSS");

    const QList<QPair<QString, QString> > jetons = {
        { QStringLiteral("@fond@"), QString::fromLatin1(p.fond) },
        { QStringLiteral("@carte@"), QString::fromLatin1(p.carte) },
        { QStringLiteral("@bordureChamp@"), QString::fromLatin1(p.bordureChamp) },
        { QStringLiteral("@bordure@"), QString::fromLatin1(p.bordure) },
        { QStringLiteral("@texte@"), QString::fromLatin1(p.texte) },
        { QStringLiteral("@doux@"), QString::fromLatin1(p.doux) },
        { QStringLiteral("@lateral@"), QString::fromLatin1(p.lateral) },
        { QStringLiteral("@survol@"), QString::fromLatin1(p.survol) },
        { QStringLiteral("@champ@"), QString::fromLatin1(p.champ) },
        { QStringLiteral("@piste@"), QString::fromLatin1(p.piste) },
        { QStringLiteral("@patrimoine@"), QString::fromLatin1(p.patrimoine) },
        { QStringLiteral("@badgeFond@"), QString::fromLatin1(p.badgeFond) },
        { QStringLiteral("@badgeTexte@"), QString::fromLatin1(p.badgeTexte) },
        { QStringLiteral("@vert@"), QString::fromLatin1(p.vert) },
        { QStringLiteral("@rouge@"), QString::fromLatin1(p.rouge) },
        { QStringLiteral("@orange@"), QString::fromLatin1(p.orange) },
        { QStringLiteral("@bleu@"), QString::fromLatin1(p.bleu) },
        { QStringLiteral("@accentFonce@"), accentFonce },
        { QStringLiteral("@accentTexte@"), accentTexte },
        { QStringLiteral("@accentPale@"), accentPale },
        { QStringLiteral("@surAccent@"), surAccent },
        { QStringLiteral("@accent@"), accent.name() },
    };
    for (int i = 0; i < jetons.size(); ++i) css.replace(jetons.at(i).first, jetons.at(i).second);
    return css;
}
