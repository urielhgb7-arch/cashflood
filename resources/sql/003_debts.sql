-- ---------------------------------------------------------------------------
-- 003_debts.sql - Gestion des dettes et creances
-- Auteur : Groupe 08
-- Pas de point-virgule dans les commentaires (decoupage SQL simple)
-- ---------------------------------------------------------------------------

CREATE TABLE IF NOT EXISTS debts (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    title        TEXT    NOT NULL,
    counterparty TEXT,
    kind         TEXT    NOT NULL CHECK (kind IN ('payable', 'receivable')),
    total_amount INTEGER NOT NULL CHECK (total_amount > 0),
    paid_amount  INTEGER NOT NULL DEFAULT 0 CHECK (paid_amount >= 0),
    created_date TEXT    NOT NULL,
    due_date     TEXT,
    notes        TEXT
);

CREATE INDEX IF NOT EXISTS idx_debts_kind ON debts(kind);
CREATE INDEX IF NOT EXISTS idx_debts_due  ON debts(due_date);
