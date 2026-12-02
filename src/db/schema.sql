-- ============================================================================
--  Ca$hfl00d : schema SQLite (version 1) -- identique a DatabaseManager::creerSchema()
--  Montants : INTEGER dans la plus petite unite (1 FCFA). Dates : TEXT 'YYYY-MM-DD'.
--  A executer avec : PRAGMA foreign_keys = ON;  (desactive par defaut dans SQLite)
-- ============================================================================
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS comptes (
  id              INTEGER PRIMARY KEY AUTOINCREMENT,
  nom             TEXT    NOT NULL UNIQUE,
  type            TEXT    NOT NULL DEFAULT 'Portefeuille',
  solde_initial   INTEGER NOT NULL DEFAULT 0,
  ordre_affichage INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE IF NOT EXISTS categories (
  id              INTEGER PRIMARY KEY AUTOINCREMENT,
  nom             TEXT    NOT NULL UNIQUE,
  code_couleur    TEXT    NOT NULL DEFAULT '#888888',
  plafond_mensuel INTEGER CHECK (plafond_mensuel IS NULL OR plafond_mensuel >= 0)  -- NULL = pas de plafond
);

CREATE TABLE IF NOT EXISTS transactions_recurrentes (
  id                 INTEGER PRIMARY KEY AUTOINCREMENT,
  libelle            TEXT    NOT NULL,
  compte_id          INTEGER NOT NULL REFERENCES comptes(id)    ON DELETE CASCADE,
  categorie_id       INTEGER          REFERENCES categories(id) ON DELETE SET NULL,
  type_op            TEXT    NOT NULL CHECK (type_op IN ('revenu','depense')),
  montant            INTEGER NOT NULL CHECK (montant > 0),
  frequence          TEXT    NOT NULL CHECK (frequence IN ('hebdomadaire','mensuelle','annuelle')),
  prochaine_echeance TEXT    NOT NULL,
  active             INTEGER NOT NULL DEFAULT 1
);

CREATE TABLE IF NOT EXISTS transactions (
  id            INTEGER PRIMARY KEY AUTOINCREMENT,
  compte_id     INTEGER NOT NULL REFERENCES comptes(id)    ON DELETE CASCADE,
  categorie_id  INTEGER          REFERENCES categories(id) ON DELETE SET NULL,
  type_op       TEXT    NOT NULL CHECK (type_op IN ('revenu','depense')),
  montant       INTEGER NOT NULL CHECK (montant > 0),
  date_op       TEXT    NOT NULL,
  description   TEXT    NOT NULL DEFAULT '',
  recurrence_id INTEGER          REFERENCES transactions_recurrentes(id) ON DELETE SET NULL
);

CREATE INDEX IF NOT EXISTS idx_tx_date   ON transactions(date_op);
CREATE INDEX IF NOT EXISTS idx_tx_compte ON transactions(compte_id);
CREATE INDEX IF NOT EXISTS idx_tx_cat    ON transactions(categorie_id);
CREATE INDEX IF NOT EXISTS idx_rec_ech   ON transactions_recurrentes(prochaine_echeance);

PRAGMA user_version = 1;
