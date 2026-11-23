-- ---------------------------------------------------------------------------
-- 001_init.sql - Schéma initial de la base de données Ca$hfl00d (SQLite)
-- Auteur : Groupe 08
-- Règle : tous les montants sont stockés sous forme d'entiers (plus petite
--         unité monétaire), jamais en REAL/DOUBLE pour éviter les erreurs d'arrondi.
-- ---------------------------------------------------------------------------

-- Activation obligatoire des clés étrangères pour garantir l'intégrité référentielle
PRAGMA foreign_keys = ON;

-- Table des comptes (F2 : créer, modifier, réorganiser par position, supprimer)
-- Le solde courant n'est pas stocké : il est calculé par AccountService à partir de initial_balance
CREATE TABLE IF NOT EXISTS accounts (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    name            TEXT    NOT NULL,
    type            TEXT    NOT NULL,
    initial_balance INTEGER NOT NULL DEFAULT 0,
    currency        TEXT    NOT NULL DEFAULT 'XOF',
    color           TEXT,
    position        INTEGER NOT NULL DEFAULT 0
);

-- Table des catégories (F3 : revenus, dépenses ou mixtes)
CREATE TABLE IF NOT EXISTS categories (
    id    INTEGER PRIMARY KEY AUTOINCREMENT,
    name  TEXT    NOT NULL UNIQUE,
    kind  TEXT    NOT NULL CHECK (kind IN ('income', 'expense', 'both')),
    color TEXT,
    icon  TEXT
);

-- Insertion de la catégorie par défaut (id = 1) vers laquelle basculent les transactions
-- lorsqu'une catégorie personnalisée est supprimée
INSERT OR IGNORE INTO categories (id, name, kind, color, icon)
VALUES (1, 'Non catégorisé', 'both', '#64748B', 'tag');

-- Table des transactions financières (F1 : CRUD et catégorisation, F5 : recherche et filtres)
-- Le montant est toujours positif ou nul ; c'est la colonne kind qui indique s'il s'agit d'un revenu ou d'une dépense
CREATE TABLE IF NOT EXISTS transactions (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    account_id  INTEGER NOT NULL REFERENCES accounts(id)   ON DELETE CASCADE,
    category_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE RESTRICT,
    kind        TEXT    NOT NULL CHECK (kind IN ('income', 'expense')),
    amount      INTEGER NOT NULL CHECK (amount >= 0),
    date        TEXT    NOT NULL, -- Date au format ISO 8601 (AAAA-MM-JJ) pour permettre le tri lexicographique
    description TEXT
);

-- Table des budgets (F4 : plafond de dépenses sur une période donnée)
CREATE TABLE IF NOT EXISTS budgets (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    name         TEXT    NOT NULL,
    limit_amount INTEGER NOT NULL CHECK (limit_amount > 0),
    period       TEXT    NOT NULL DEFAULT 'monthly',
    start_date   TEXT    NOT NULL,
    active       INTEGER NOT NULL DEFAULT 1
);

-- Table de liaison permettant à un budget de couvrir une ou plusieurs catégories
CREATE TABLE IF NOT EXISTS budget_categories (
    budget_id   INTEGER NOT NULL REFERENCES budgets(id)    ON DELETE CASCADE,
    category_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE CASCADE,
    PRIMARY KEY (budget_id, category_id)
);

-- Index dédiés au filtrage par plage de dates, par compte et par catégorie (F5 et calculs F4)
CREATE INDEX IF NOT EXISTS idx_transactions_date     ON transactions(date);
CREATE INDEX IF NOT EXISTS idx_transactions_account  ON transactions(account_id);
CREATE INDEX IF NOT EXISTS idx_transactions_category ON transactions(category_id);
