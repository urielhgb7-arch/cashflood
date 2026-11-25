/**
 * @file DebtRepository.h
 * @brief Accès SQLite CRUD pour les dettes et créances (table debts).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_DEBTREPOSITORY_H
#define CASHFLOOD_DB_DEBTREPOSITORY_H

#include "models/Debt.h"

#include <QList>
#include <QString>

class DatabaseManager;

/**
 * @brief Gère la persistance SQLite des dettes à payer et créances à recevoir.
 */
class DebtRepository
{
public:
    explicit DebtRepository(DatabaseManager &dbManager);

    bool insert(Debt &debt);
    bool update(const Debt &debt);
    bool remove(int id);
    bool findById(int id, Debt &out) const;
    QList<Debt> findAll() const;
    QString lastError() const;

private:
    DatabaseManager &m_dbManager;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_DB_DEBTREPOSITORY_H
