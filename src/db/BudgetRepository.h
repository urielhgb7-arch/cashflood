/**
 * @file BudgetRepository.h
 * @brief Accès SQLite pour les budgets et leur table de liaison budget_categories (F4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_BUDGETREPOSITORY_H
#define CASHFLOOD_DB_BUDGETREPOSITORY_H

#include "models/Budget.h"

#include <QList>
#include <QString>

class DatabaseManager;

/**
 * @brief Gère le CRUD atomique des budgets et de leurs catégories associées.
 */
class BudgetRepository
{
public:
    explicit BudgetRepository(DatabaseManager &dbManager);

    bool insert(Budget &budget);
    bool update(const Budget &budget);
    bool remove(int id);
    bool findById(int id, Budget &out) const;
    QList<Budget> findAll() const;
    QString lastError() const;

private:
    QList<int> loadCategoryIds(int budgetId) const;
    bool saveCategoryIds(int budgetId, const QList<int> &categoryIds);

    DatabaseManager &m_dbManager;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_DB_BUDGETREPOSITORY_H
