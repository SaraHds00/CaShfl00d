#ifndef IMPORTEXPORTSERVICE_H
#define IMPORTEXPORTSERVICE_H

// ============================================================================
//  ImportExportService : echange de donnees (CSV, JSON, XML) - bonus du Pole 2.
//
//  - Export : toutes les transactions (JSON et XML ajoutent aussi les comptes
//    et les categories, pour pouvoir tout restaurer).
//  - Import : TOUT OU RIEN. Le fichier est d'abord lu et verifie en entier ; s'il
//    contient la moindre erreur, rien n'est importe et on renvoie les premieres
//    erreurs avec leur numero de ligne. Sinon l'import se fait dans UNE transaction
//    SQL (commencerLot / validerLot) : un echec en cours de route annule tout.
//  - Les doublons (meme date, compte, categorie, type, montant et description)
//    sont ignores, pour qu'importer deux fois le meme fichier ne double pas les chiffres.
//  - Comptes et categories inconnus sont crees automatiquement.
//  - Le frontend n'ecrit jamais de SQL : tout passe par le FinanceController.
// ============================================================================

#include "FinanceController.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

class ImportExportService {
public:
    enum class Format { Csv, Json, Xml };

    struct ResultatImport {
        bool succes = false;
        int transactionsImportees = 0;
        int doublonsIgnores = 0;
        int comptesCrees = 0;
        int categoriesCreees = 0;
        int erreursTotal = 0;          // nombre d'erreurs detectees dans le fichier
        QStringList erreurs;           // les premieres, ex. "Ligne 12 : montant invalide"
        QString message;               // phrase prete a afficher a l'utilisateur
    };

    explicit ImportExportService(FinanceController* controleur);

    static bool formatDepuisChemin(const QString& chemin, Format* format);   // selon l'extension du fichier
    static QString extension(Format format);                                  // "csv", "json", "xml"
    static QString nomFormat(Format format);                                  // "CSV", "JSON", "XML"

    // Export
    QByteArray exporterVersOctets(Format format) const;
    bool exporter(const QString& chemin, Format format, QString* messageErreur = nullptr) const;

    // Import
    ResultatImport importerDepuisOctets(const QByteArray& donnees, Format format);
    ResultatImport importer(const QString& chemin, Format format);

private:
    FinanceController* m_ctrl;
};

#endif // IMPORTEXPORTSERVICE_H
