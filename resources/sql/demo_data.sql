-- ---------------------------------------------------------------------------
-- demo_data.sql - Jeu de donnees de demonstration pour Ca$hfl00d (F1 a F6, B1 a B5)
-- Auteur : Groupe 08
-- Pas de point-virgule dans les commentaires (decoupage SQL simple)
-- Toutes les donnees sont strictement fictives et exprimees en XOF (entiers)
-- ---------------------------------------------------------------------------

INSERT INTO accounts (name, type, initial_balance, currency, color, position)
VALUES
    ('Compte Courant', 'bank', 250000, 'XOF', '#2563EB', 0),
    ('Mobile Money', 'mobile_money', 150000, 'XOF', '#F59E0B', 1),
    ('Epargne Projet', 'savings', 180000, 'XOF', '#10B981', 2),
    ('Portefeuille', 'wallet', 40000, 'XOF', '#8B5CF6', 3);

INSERT OR IGNORE INTO categories (name, kind, color, icon)
VALUES
    ('Salaire', 'income', '#10B981', 'salary'),
    ('Freelance', 'income', '#06B6D4', 'briefcase'),
    ('Logement', 'expense', '#EF4444', 'home'),
    ('Alimentation', 'expense', '#F97316', 'utensils'),
    ('Transport', 'expense', '#3B82F6', 'bus'),
    ('Loisirs', 'expense', '#A855F7', 'film'),
    ('Sante', 'expense', '#EC4899', 'heart');

INSERT OR IGNORE INTO tags (name, color)
VALUES
    ('Essentiel', '#2563EB'),
    ('Travail', '#0D9488'),
    ('Personnel', '#9333EA'),
    ('Urgent', '#DC2626');

INSERT INTO transactions (account_id, category_id, kind, amount, date, description)
VALUES
    (1, (SELECT id FROM categories WHERE name = 'Salaire'), 'income', 350000, '2026-10-01', 'Salaire mensuel octobre'),
    (1, (SELECT id FROM categories WHERE name = 'Logement'), 'expense', 95000, '2026-10-03', 'Loyer appartement octobre'),
    (2, (SELECT id FROM categories WHERE name = 'Alimentation'), 'expense', 32500, '2026-10-08', 'Courses marche et supermarche'),
    (4, (SELECT id FROM categories WHERE name = 'Transport'), 'expense', 14000, '2026-10-12', 'Carburant et deplacements'),
    (1, (SELECT id FROM categories WHERE name = 'Freelance'), 'income', 75000, '2026-10-18', 'Mission developpement Qt'),
    (2, (SELECT id FROM categories WHERE name = 'Loisirs'), 'expense', 18000, '2026-10-22', 'Sortie cinema et restaurant'),
    (1, (SELECT id FROM categories WHERE name = 'Salaire'), 'income', 350000, '2026-11-01', 'Salaire mensuel novembre'),
    (1, (SELECT id FROM categories WHERE name = 'Logement'), 'expense', 95000, '2026-11-03', 'Loyer appartement novembre'),
    (2, (SELECT id FROM categories WHERE name = 'Alimentation'), 'expense', 48500, '2026-11-07', 'Courses de la semaine'),
    (4, (SELECT id FROM categories WHERE name = 'Transport'), 'expense', 12500, '2026-11-11', 'Abonnement transport urbain'),
    (1, (SELECT id FROM categories WHERE name = 'Sante'), 'expense', 21000, '2026-11-15', 'Pharmacie et consultation'),
    (2, (SELECT id FROM categories WHERE name = 'Loisirs'), 'expense', 24000, '2026-11-19', 'Concert et livres techniques');

INSERT INTO budgets (name, limit_amount, period, start_date, active)
VALUES
    ('Budget Alimentation', 45000, 'monthly', '2026-11-01', 1),
    ('Budget Logement & Transport', 120000, 'monthly', '2026-11-01', 1),
    ('Budget Loisirs', 30000, 'monthly', '2026-11-01', 1);

INSERT INTO budget_categories (budget_id, category_id)
VALUES
    (1, (SELECT id FROM categories WHERE name = 'Alimentation')),
    (2, (SELECT id FROM categories WHERE name = 'Logement')),
    (2, (SELECT id FROM categories WHERE name = 'Transport')),
    (3, (SELECT id FROM categories WHERE name = 'Loisirs'));

INSERT INTO transaction_tags (transaction_id, tag_id)
VALUES
    (2, (SELECT id FROM tags WHERE name = 'Essentiel')),
    (5, (SELECT id FROM tags WHERE name = 'Travail')),
    (8, (SELECT id FROM tags WHERE name = 'Essentiel')),
    (9, (SELECT id FROM tags WHERE name = 'Essentiel')),
    (12, (SELECT id FROM tags WHERE name = 'Personnel'));

INSERT INTO recurring_transactions (account_id, category_id, kind, amount, description, frequency, next_due, end_date, active)
VALUES
    (1, (SELECT id FROM categories WHERE name = 'Logement'), 'expense', 95000, 'Loyer mensuel automatique', 'monthly', '2026-12-03', NULL, 1),
    (1, (SELECT id FROM categories WHERE name = 'Salaire'), 'income', 350000, 'Virement salaire mensuel', 'monthly', '2026-12-01', NULL, 1);

INSERT INTO debts (title, counterparty, kind, total_amount, paid_amount, created_date, due_date, notes)
VALUES
    ('Pret ordinateur professionnel', 'Banque Atlantique', 'payable', 320000, 140000, '2026-08-15', '2026-12-20', 'Echeances mensuelles de 45 000 XOF'),
    ('Avance mission conseil', 'Cabinet Horizon', 'receivable', 150000, 50000, '2026-10-10', '2026-11-30', 'Solde attendu apres livraison finale'),
    ('Achat materiel studio', 'Sami Diallo', 'payable', 85000, 85000, '2026-07-01', '2026-09-30', 'Regle integralement');
