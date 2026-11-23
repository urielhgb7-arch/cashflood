/**
 * @file AccountRepository.h
 * @brief Accès SQLite pour les comptes financiers (F2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_ACCOUNTREPOSITORY_H
#define CASHFLOOD_DB_ACCOUNTREPOSITORY_H

#include "models/Account.h"

#include <QList>
#include <QString>

class DatabaseManager;

/**
 * @brief Gère la persistance CRUD et l'ordonnancement (glisser-déposer) de la table accounts.
 */
class AccountRepository
{
public:
    explicit AccountRepository(DatabaseManager &dbManager);

    bool insert(Account &account);
    bool update(const Account &account);
    bool remove(int id);
    bool findById(int id, Account &out) const;
    QList<Account> findAll() const;
    bool updatePositions(const QList<int> &orderedIds);
    QString lastError() const;

private:
    DatabaseManager &m_dbManager;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_DB_ACCOUNTREPOSITORY_H
