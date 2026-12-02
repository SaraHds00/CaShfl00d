# Integration base de donnees <-> backend

## Architecture
```
Frontend (Qt Widgets)  -->  FinanceController (backend/)  -->  Db::DatabaseManager (src/db/)  -->  SQLite
```
Le frontend n'appelle que `FinanceController`. Le controleur emet `donneesActualisees()` apres chaque
modification reussie, et `erreurSurvenue(message)` en cas d'echec (message pret a afficher).

## Deux familles de types, volontairement separees
- `backend/Models.h` : types du metier et de l'interface (enums `TypeCompte`, `TypeTransaction`, montants en `double`).
- `src/db/dbmodels.h` : types de la base, dans le namespace `Db` (montants entiers en FCFA, types en texte).
- `FinanceController.cpp` contient TOUTES les conversions (bloc `namespace { ... }` en haut du fichier).

## Regles a connaitre
- Montants : `double` cote backend/frontend, arrondis au franc (1 FCFA) a l'ecriture en base.
- Filtres : `compteId = -1` et `categorieId = -1` = "tous" ; `categorieId = 0` = "sans categorie".
- Alerte budget a 85 %, depassement au-dela de 100 %.
- Frequences de recurrence : hebdomadaire, mensuelle, annuelle (la quotidienne a ete retiree : non prevue par la feuille de route).
- Supprimer un compte supprime ses transactions (demander confirmation avec `nombreTransactionsCompte`).
- `reinitialiserDonnees()` remet aussi les categories par defaut.
- Ne PAS ajouter `tst_databasemanager.cpp` ni `tests/` a l'application : ils ont leur propre `main()`.

## Tests
```
cmake -S tests -B build-tests -G Ninja && cmake --build build-tests
./build-tests/tst_databasemanager && ./build-tests/tst_financecontroller
```
