#include "theme.h"

QString Theme::feuilleDeStyle()
{
    return QStringLiteral(R"CSS(
QMainWindow, QStackedWidget, QScrollArea, QScrollArea > QWidget > QWidget { background: #f3f4f6; }
QLabel { color: #111827; }
QLabel#titrePage { font-size: 20px; font-weight: bold; }
QLabel#sousTitre { color: #6b7280; }
QLabel#valeurKpi { font-size: 22px; font-weight: bold; }
QLabel#titreKpi { color: #6b7280; }
QFrame#carte { background: #ffffff; border: 1px solid #e5e7eb; border-radius: 10px; }
QWidget#barreLaterale { background: #1f2937; }
QWidget#barreLaterale QLabel { color: #e5e7eb; }
QLabel#logo { font-size: 18px; font-weight: bold; color: #ffffff; }
QLabel#titreSection { color: #9ca3af; font-size: 11px; font-weight: bold; }
QFrame#patrimoine { background: #111827; border-radius: 8px; }
QLabel#valeurPatrimoine { font-size: 17px; font-weight: bold; color: #34d399; }
QListWidget#menu { background: transparent; border: none; color: #d1d5db; outline: 0; font-size: 13px; }
QListWidget#menu::item { padding-left: 8px; border-radius: 6px; }
QListWidget#menu::item:selected { background: #2563eb; color: #ffffff; }
QListWidget#menu::item:hover:!selected { background: #374151; }
QListWidget#listeComptes { background: transparent; border: none; color: #d1d5db; outline: 0; }
QListWidget#listeComptes::item { padding: 3px 4px; }
QToolBar { background: #ffffff; border-bottom: 1px solid #e5e7eb; spacing: 8px; padding: 6px; }
QPushButton { background: #ffffff; border: 1px solid #d1d5db; border-radius: 6px; padding: 6px 12px; color: #111827; }
QPushButton:hover { background: #f3f4f6; }
QPushButton:disabled { color: #9ca3af; }
QPushButton#primaire { background: #2563eb; border-color: #2563eb; color: #ffffff; font-weight: bold; }
QPushButton#primaire:hover { background: #1d4ed8; }
QPushButton#danger { background: #ffffff; border-color: #ef4444; color: #dc2626; }
QPushButton#danger:hover { background: #fef2f2; }
QPushButton#petit { padding: 3px 8px; }
QTableWidget { background: #ffffff; border: 1px solid #e5e7eb; border-radius: 8px;
               gridline-color: #f3f4f6; alternate-background-color: #f9fafb; color: #111827; }
QHeaderView::section { background: #f3f4f6; color: #374151; border: none; border-bottom: 1px solid #e5e7eb; padding: 6px; font-weight: bold; }
QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox { background: #ffffff; border: 1px solid #d1d5db; border-radius: 6px; padding: 5px 8px; color: #111827; }
QStatusBar { background: #ffffff; color: #374151; border-top: 1px solid #e5e7eb; }
QGroupBox { background: #ffffff; border: 1px solid #e5e7eb; border-radius: 10px; margin-top: 14px; padding: 14px; font-weight: bold; }
QGroupBox::title { subcontrol-origin: margin; left: 14px; padding: 0 6px; color: #374151; }
)CSS");
}
