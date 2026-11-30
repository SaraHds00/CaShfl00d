# CaShfl00d

Application de gestion financière personnelle en **C++** et **Qt** avec base de données intégrée : gestion des comptes (*MTN Mobile Money*, *Épargne*, *Portefeuille*, *Banque*, etc.), suivi mensuel et annuel (sur 12 mois) des transactions, gestion des budgets par catégorie, recherche et filtrage multi-critères, réinitialisation sécurisée, et fonctionnalités bonus retenues (graphiques interactifs et rapports financiers, import/export CSV/JSON/XML, thèmes clair/sombre et personnalisation, transactions récurrentes et échéances).

## Organisation du dépôt

| Dossier | Contenu |
| :--- | :--- |
| `database/` | Schéma des tables, script/module d'initialisation et d'accès à la base de données intégrée (sans dépendance imposée à un SGBD précis) |
| `backend/` | Logique métier C++ : gestion des comptes, transactions, budgets, calculs instantanés (revenus, dépenses, économies/pertes), filtrage, réinitialisation et bonus |
| `frontend/` | Interface graphique Qt Widgets : vues mensuelle/annuelle, tableaux, formulaires, graphiques, thèmes et boîtes de dialogue |
| `docs/` | Cahier des charges, feuilles de route par pôle, diagrammes UML (classes et séquence) et manuel d'utilisation |

Le contrat d'interface entre `database/`, `backend/` et `frontend/` (noms de champs, types de comptes, signatures de méthodes et formats d'échange) est la référence commune du groupe. Aucune modification de structure ou de signature ne se fait sans validation.

## Prérequis

* **Git**
* **Compilateur C++** compatible avec votre environnement Qt
* **Qt** (Qt Widgets, et module de graphiques si utilisé pour les visualisations)
* **Système de base de données intégrée** choisi par le pôle données et validé avec le backend

## Installation et utilisation

### Base de données (`database/`)

1. Préparer ou initialiser la base de données intégrée selon le schéma convenu (comptes avec type, transactions liées à un compte et datées, catégories/budgets, réinitialisation et récurrences si actives).
2. Vérifier que les opérations de lecture, d'écriture, de mise à jour, de suppression et de remise à zéro fonctionnent proprement avant le branchement complet.

### Backend (`backend/`)

1. Compiler les modules de logique métier C++ avec le projet Qt.
2. Vérifier les règles de calcul en temps réel (revenus, dépenses, épargne/solde net, pertes/déficits) sur une vue mensuelle et annuelle, ainsi que le lien de chaque transaction avec son compte (`compte_id`).

### Frontend (`frontend/`)

1. Ouvrir le projet `.pro` ou `CMakeLists.txt` dans **Qt Creator**.
2. Compiler et lancer l'application depuis Qt Creator (ou via le terminal selon l'environnement configuré).
3. Tester les parcours complets : création/modification/suppression/réorganisation des comptes, gestion des transactions, suivi des budgets, filtrage multi-critères, réinitialisation et fonctionnalités bonus activées.

## Règles de travail

* **Priorité au socle avant les bonus :** on sécurise d'abord la compilation sans erreur, l'exécution stable et les fonctionnalités principales (comptes, transactions mensuelles/annuelles, budgets, filtres, réinitialisation) avant d'ajouter ou finaliser les bonus.
* **Une branche par tâche, créée à partir de `main` :** par exemple `feature/database-schema`, `feature/backend-transactions`, `feature/frontend-ui`.
* **Avant de commencer une tâche :** récupérer la dernière version à jour (`git checkout main` puis `git pull`).
* **Pas de push direct non contrôlé sur `main` :** chaque modification est vérifiée (compilation et tests de base) avant d'être intégrée dans `main`.
* **Ne jamais pousser de fichiers temporaires ou lourds :** les dossiers de build (`build-*`), fichiers objets ou binaires générés restent exclus via `.gitignore`.
* **Authenticité du code :** chaque membre doit comprendre et pouvoir expliquer le code qu'il produit ou intègre.
