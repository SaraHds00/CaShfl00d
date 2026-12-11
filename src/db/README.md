# Pôle 1 : Base de données de Ca$hfl00d

Module de persistance (SQLite via `QSqlDatabase`). **Personne d'autre n'écrit de SQL** : le backend
appelle `DatabaseManager`, le frontend appelle le backend.

- Statut : compile sans warning (Qt 5.15 en C++11 et Qt 6.4, GCC), **21 tests unitaires passent** (`tst_databasemanager`).
- Schéma complet : [`schema.sql`](schema.sql)

## Intégration (2 minutes)
1. Copier `dbmodels.h`, `databasemanager.h`, `databasemanager.cpp` dans le projet (ex. `src/db/`).
2. **qmake** : `include(cashfl00d_db.pri)` ou `QT += sql`. **CMake** : composant `Sql` + ajouter les 3 fichiers.
3. Dans `main()`, avant tout :
```cpp
QCoreApplication::setApplicationName("Cashfl00d");   // dossier de données propre à l'app
if (!DatabaseManager::instance().initialiserBase()) {
    QMessageBox::critical(nullptr, "Erreur", DatabaseManager::instance().derniereErreur());
    return 1;
}
```
4. Lancer les tests : `cmake -S src/db -B build-db && cmake --build build-db && ./build-db/tst_databasemanager`

## Conventions à connaître (backend et frontend)
- **Montants = `qint64`** dans la plus petite unité (1 FCFA). Jamais de `double` pour l'argent.
  Conversion depuis un `QDoubleSpinBox` : `qRound(valeur)` (ou `qRound(valeur*100)` si centimes).
- `Transaction.type` : `Ops::Revenu` / `Ops::Depense`. `montant` est toujours **> 0** ; le signe vient du type.
- `categorieId == 0` = « sans catégorie ». Filtrer ces lignes : `categorieId = -1`.
- `recurrenceId > 0` = transaction générée par une récurrence (remplace `est_recurrente`).
- Erreur : les méthodes renvoient `false` / `-1` / liste vide ; message **prêt à afficher** dans
  `derniereErreur()` et signal `erreur(QString)`.
- **Supprimer un compte supprime ses transactions** (CASCADE) : appeler d'abord
  `nombreTransactionsCompte(id)` et demander confirmation. Supprimer une catégorie garde les
  transactions (elles passent « sans catégorie »).
- Dates stockées en `YYYY-MM-DD` ; les structures exposent des `QDate`.

## Aide-mémoire pour le backend (`FinanceController`)
| Besoin | Méthode |
|---|---|
| Solde d'un compte / patrimoine global | `soldeActuel(id)`, `patrimoineTotal()` |
| Bilan 12 mois (histogramme) | `bilanAnnuel(annee)` → 12 × `BilanMensuel` |
| Camembert par catégorie | `repartitionCategories(annee, mois)` (`mois=0` : année entière) |
| Revenus/dépenses d'une période (cartes KPI) | `totauxPeriode(annee, mois)` |
| Consommation d'un budget | `depensesCategorieMois(catId, annee, mois)` vs `Categorie::plafondMensuel` |
| 5 dernières opérations | `dernieresTransactions(5)` |
| Filtres page Transactions | `rechercherTransactions(FiltreTransactions)` (mot-clé insensible casse/accents) |
| Réordonner les comptes | `deplacerCompte(id, versLeHaut)` ou `mettreAJourOrdreComptes(ids)` |
| Échéances au démarrage | `genererEcheancesDues(QDate::currentDate())` (atomique, rattrape les périodes manquées) |
| Import en masse (CSV/JSON/XML) | `commencerTransaction()` … `validerTransaction()` / `annulerTransaction()` (imbriquable) |
| Réinitialisation | `reinitialiserDonnees()` (remet les 9 catégories par défaut) |
| Sauvegarde / restauration | `sauvegarderVers(chemin)`, `restaurerDepuis(chemin)` |
| Données de démo / test de charge | `chargerDonneesDemo(2026, 25)` (≈ 300 lignes ; `800` ≈ 10 000) |

Les budgets > 85 % / 100 % (alertes) sont à calculer côté backend à partir de `depensesCategorieMois`.

## Schéma (diagramme ER, rendu automatiquement par GitHub)
```mermaid
erDiagram
    COMPTES ||--o{ TRANSACTIONS : contient
    CATEGORIES |o--o{ TRANSACTIONS : classe
    COMPTES ||--o{ TRANSACTIONS_RECURRENTES : "est debite par"
    CATEGORIES |o--o{ TRANSACTIONS_RECURRENTES : classe
    TRANSACTIONS_RECURRENTES |o--o{ TRANSACTIONS : genere
    COMPTES {
        int id PK
        text nom UK
        text type
        int solde_initial
        int ordre_affichage
    }
    CATEGORIES {
        int id PK
        text nom UK
        text code_couleur
        int plafond_mensuel "NULL = aucun"
    }
    TRANSACTIONS {
        int id PK
        int compte_id FK "CASCADE"
        int categorie_id FK "SET NULL"
        text type_op "revenu|depense"
        int montant "> 0"
        text date_op "YYYY-MM-DD"
        text description
        int recurrence_id FK "SET NULL"
    }
    TRANSACTIONS_RECURRENTES {
        int id PK
        text libelle
        int compte_id FK "CASCADE"
        int categorie_id FK "SET NULL"
        text type_op
        int montant
        text frequence "hebdomadaire|mensuelle|annuelle"
        text prochaine_echeance
        int active
    }
```

## Décisions de conception (à reprendre dans le rapport)
- **Entiers pour l'argent** : les flottants binaires sont inexacts (0.1 + 0.2 ≠ 0.3).
- **Le solde actuel n'est pas stocké** : donnée dérivée, la stocker créerait des incohérences.
- **Clés étrangères + `CHECK`** : la base se défend seule, même si une validation du frontend est oubliée.
- **`CASCADE` sur le compte, `SET NULL` sur la catégorie** : un compte supprimé n'a plus de sens sans ses
  opérations ; une catégorie supprimée ne doit pas faire perdre l'historique.
- **Filtre par plage de dates** (`>=` et `<`) plutôt que `LIKE` : utilise l'index sur `date_op`.
- **Mot-clé filtré en C++** : le `LIKE` de SQLite ignore la casse seulement pour l'ASCII (« Épicerie »).
- **Budget = plafond sur une catégorie** (simplification assumée de la définition « une ou plusieurs catégories »).
- **`PRAGMA user_version`** : prépare les migrations futures du schéma.

## Workflow Git conseillé pour toute l'équipe
- Une branche par pôle : `pole-bdd`, `pole-backend`, `pole-frontend`. `main` ne contient que du code qui **compile**.
- Intégrer via Pull Request, relue par une autre personne ; on ne pousse jamais directement sur `main`.
- Petits commits explicites (`bdd: filtrage par mois`), 1 à 2 par jour minimum : l'historique prouve
  l'authenticité du travail de chacun.
- **Se mettre d'accord aujourd'hui** sur : version de Qt, CMake ou qmake, présence du module **Qt Charts**,
  et ne jamais versionner `*.user`, `build-*` ni les `.db` (voir `.gitignore`).
- Avant de rendre : cloner le dépôt dans un dossier vide, compiler et lancer sur une machine propre.
