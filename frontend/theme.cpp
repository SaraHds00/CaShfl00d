#include "theme.h"

// Theme clair, aux couleurs du prototype retenu : vert emeraude (#059669),
// barre laterale claire, cartes blanches a bordure fine, carte "Patrimoine" sombre.
QString Theme::feuilleDeStyle()
{
    return QStringLiteral(R"CSS(
QMainWindow, QStackedWidget, QScrollArea, QScrollArea > QWidget > QWidget { background: #f9fafb; }
QLabel { color: #111827; }
QLabel#titrePage { font-size: 22px; font-weight: bold; }
QLabel#sousTitre { color: #6b7280; }
QLabel#titreCarte { font-size: 14px; font-weight: bold; }
QLabel#titreKpi { color: #6b7280; font-size: 11px; font-weight: bold; }
QLabel#valeurKpi { font-size: 22px; font-weight: bold; }
QLabel#noteKpi { color: #6b7280; font-size: 12px; }
QFrame#carte { background: #ffffff; border: 1px solid #e5e7eb; border-radius: 10px; }

QMenuBar { background: #ffffff; border-bottom: 1px solid #e5e7eb; color: #111827; }
QMenuBar::item { padding: 5px 10px; background: transparent; }
QMenuBar::item:selected { background: #ecfdf5; color: #047857; }
QMenu { background: #ffffff; border: 1px solid #e5e7eb; color: #111827; }
QMenu::item { padding: 6px 24px; }
QMenu::item:selected { background: #ecfdf5; color: #047857; }
QMenu::separator { height: 1px; background: #e5e7eb; margin: 4px 8px; }

QWidget#barreLaterale { background: #f3f4f6; border-right: 1px solid #e5e7eb; }
QWidget#barreLaterale QLabel { color: #111827; background: transparent; }
QWidget#barreLaterale QLabel#titreSection { color: #6b7280; font-size: 11px; font-weight: bold; }
QListWidget#menu { background: transparent; border: none; outline: 0; }
QListWidget#menu::item { background: transparent; border: none; }
QListWidget#menu::item:selected { background: transparent; }
QListWidget#listeComptes { background: transparent; border: none; outline: 0; }
QListWidget#listeComptes::item { background: transparent; }
QWidget#navItem[actif="true"] { background: #059669; border-radius: 8px; }
QWidget#navItem[actif="false"]:hover { background: #e5e7eb; border-radius: 8px; }
QLabel#navTexte { color: #374151; font-size: 13px; }
QLabel#navTexte[actif="true"] { color: #ffffff; font-weight: bold; }
QLabel#badgeBonus { background: #dbeafe; color: #1d4ed8; border-radius: 7px; padding: 1px 7px; font-size: 10px; }
QFrame#carteCompte { background: #ffffff; border: 1px solid #e5e7eb; border-radius: 8px; }
QLabel#nomCompte { font-size: 11px; font-weight: bold; }
QWidget#barreLaterale QLabel#typeCompte { color: #9ca3af; font-size: 10px; }
QLabel#soldeCompte { font-size: 11px; font-weight: bold; }
QFrame#patrimoine { background: #111827; border-radius: 10px; }
QWidget#barreLaterale QFrame#patrimoine QLabel#titreSection { color: #d1d5db; }
QWidget#barreLaterale QLabel#valeurPatrimoine { font-size: 20px; font-weight: bold; color: #34d399; }

QToolBar { background: #ffffff; border-bottom: 1px solid #e5e7eb; spacing: 8px; padding: 6px; }
QLabel#etiquetteBase { color: #6b7280; font-family: Consolas, "Courier New", monospace; font-size: 12px; }
QPushButton { background: #ffffff; border: 1px solid #d1d5db; border-radius: 6px; padding: 6px 12px; color: #111827; }
QPushButton:hover { background: #f3f4f6; }
QPushButton:disabled { color: #9ca3af; }
QPushButton#primaire { background: #059669; border-color: #059669; color: #ffffff; font-weight: bold; }
QPushButton#primaire:hover { background: #047857; }
QPushButton#danger { background: #ffffff; border-color: #ef4444; color: #dc2626; }
QPushButton#danger:hover { background: #fef2f2; }
QPushButton#petit { padding: 3px 8px; }
QPushButton#lien { background: transparent; border: none; color: #059669; font-weight: bold; padding: 2px 4px; }
QPushButton#lien:hover { color: #047857; text-decoration: underline; }
QTableWidget { background: #ffffff; border: 1px solid #e5e7eb; border-radius: 8px;
               gridline-color: #f3f4f6; alternate-background-color: #f9fafb; color: #111827; }
QTableWidget#tableApercu { border: none; alternate-background-color: #ffffff; }
QHeaderView::section { background: #ffffff; color: #6b7280; border: none; border-bottom: 1px solid #e5e7eb; padding: 6px; font-weight: bold; }
QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox { background: #ffffff; border: 1px solid #d1d5db; border-radius: 6px; padding: 5px 8px; color: #111827; }
QStatusBar { background: #ffffff; color: #374151; border-top: 1px solid #e5e7eb; }
QStatusBar QLabel { color: #374151; }
QLabel#etiquetteGroupe { color: #6b7280; font-family: Consolas, "Courier New", monospace; font-size: 12px; }
QGroupBox { background: #ffffff; border: 1px solid #e5e7eb; border-radius: 10px; margin-top: 14px; padding: 14px; font-weight: bold; }
QGroupBox::title { subcontrol-origin: margin; left: 14px; padding: 0 6px; color: #374151; }
)CSS");
}
