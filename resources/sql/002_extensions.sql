-- ---------------------------------------------------------------------------
-- 002_extensions.sql - Etiquettes, recurrences et parametres (B1, B4, B5)
-- Auteur : Groupe 08
-- Pas de point-virgule dans les commentaires (decoupage SQL simple)
-- ---------------------------------------------------------------------------

CREATE TABLE IF NOT EXISTS tags (
    id    INTEGER PRIMARY KEY AUTOINCREMENT,
    name  TEXT NOT NULL UNIQUE,
    color TEXT
);

CREATE TABLE IF NOT EXISTS transaction_tags (
    transaction_id INTEGER NOT NULL REFERENCES transactions(id) ON DELETE CASCADE,
    tag_id         INTEGER NOT NULL REFERENCES tags(id)         ON DELETE CASCADE,
    PRIMARY KEY (transaction_id, tag_id)
);

CREATE TABLE IF NOT EXISTS recurring_transactions (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    account_id  INTEGER NOT NULL REFERENCES accounts(id),
    category_id INTEGER NOT NULL REFERENCES categories(id),
    kind        TEXT    NOT NULL CHECK (kind IN ('income', 'expense')),
    amount      INTEGER NOT NULL CHECK (amount >= 0),
    description TEXT,
    frequency   TEXT    NOT NULL CHECK (frequency IN ('daily', 'weekly', 'monthly', 'yearly')),
    next_due    TEXT    NOT NULL,
    end_date    TEXT,
    active      INTEGER NOT NULL DEFAULT 1
);

ALTER TABLE transactions ADD COLUMN recurring_id INTEGER REFERENCES recurring_transactions(id);

CREATE TABLE IF NOT EXISTS settings (
    key   TEXT PRIMARY KEY,
    value TEXT
);

CREATE INDEX IF NOT EXISTS idx_recurring_next_due    ON recurring_transactions(next_due);
CREATE INDEX IF NOT EXISTS idx_transaction_tags_tag  ON transaction_tags(tag_id);
CREATE INDEX IF NOT EXISTS idx_transactions_recurring ON transactions(recurring_id);
