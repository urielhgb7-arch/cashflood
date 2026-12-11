-- ---------------------------------------------------------------------------
-- 004_transfers.sql - Virements internes et transferts automatiques
-- Auteur : Groupe 08
-- Pas de point-virgule dans les commentaires
-- ---------------------------------------------------------------------------

ALTER TABLE transactions ADD COLUMN is_transfer INTEGER NOT NULL DEFAULT 0;

CREATE TABLE IF NOT EXISTS recurring_transfers (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    from_account_id INTEGER NOT NULL REFERENCES accounts(id) ON DELETE CASCADE,
    to_account_id   INTEGER NOT NULL REFERENCES accounts(id) ON DELETE CASCADE,
    amount          INTEGER NOT NULL CHECK (amount > 0),
    description     TEXT,
    frequency       TEXT    NOT NULL CHECK (frequency IN ('daily', 'weekly', 'monthly', 'yearly')),
    next_due        TEXT    NOT NULL,
    end_date        TEXT,
    active          INTEGER NOT NULL DEFAULT 1
);

CREATE INDEX IF NOT EXISTS idx_recurring_transfers_next_due ON recurring_transfers(next_due);
CREATE INDEX IF NOT EXISTS idx_transactions_transfer ON transactions(is_transfer);
