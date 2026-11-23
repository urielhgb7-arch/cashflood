/**
 * @file RecurringTransactionRepository.h
 * @brief Accès SQLite pour les règles de transactions récurrentes (B5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_RECURRINGTRANSACTIONREPOSITORY_H
#define CASHFLOOD_DB_RECURRINGTRANSACTIONREPOSITORY_H

#include "models/RecurringTransaction.h"

#include <QDate>
#include <QList>
#include <QString>

class DatabaseManager;

/**
 * @brief Gère la persistance des modèles d'échéances récurrentes et la sélection des règles échues.
 */
class RecurringTransactionRepository
{
public:
    explicit RecurringTransactionRepository(DatabaseManager &dbManager);

    bool insert(RecurringTransaction &recurring);
    bool update(const RecurringTransaction &recurring);
    bool remove(int id);
    bool findById(int id, RecurringTransaction &out) const;
    QList<RecurringTransaction> findAll() const;
    QList<RecurringTransaction> findDue(const QDate &today) const;
    QString lastError() const;

private:
    DatabaseManager &m_dbManager;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_DB_RECURRINGTRANSACTIONREPOSITORY_H
