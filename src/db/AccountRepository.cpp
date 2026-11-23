/**
 * @file AccountRepository.cpp
 * @brief Implémentation des requêtes préparées SQLite pour la table accounts.
 * @author Groupe 08
 */

#include "db/AccountRepository.h"

#include "db/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

Account accountFromQuery(const QSqlQuery &query)
{
    Account account;
    account.id = query.value(0).toInt();
    account.name = query.value(1).toString();
    account.type = accountTypeFromString(query.value(2).toString());
    account.initialBalance = query.value(3).toLongLong();
    account.currency = query.value(4).toString();
    account.color = query.value(5).toString();
    account.position = query.value(6).toInt();
    return account;
}

} // namespace

AccountRepository::AccountRepository(DatabaseManager &dbManager)
    : m_dbManager(dbManager)
{
}

bool AccountRepository::insert(Account &account)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "INSERT INTO accounts (name, type, initial_balance, currency, color, position) "
        "VALUES (:name, :type, :initial_balance, :currency, :color, :position)"));
    query.bindValue(QStringLiteral(":name"), account.name);
    query.bindValue(QStringLiteral(":type"), toString(account.type));
    query.bindValue(QStringLiteral(":initial_balance"), account.initialBalance);
    query.bindValue(QStringLiteral(":currency"), account.currency);
    query.bindValue(QStringLiteral(":color"), account.color);
    query.bindValue(QStringLiteral(":position"), account.position);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible d'insérer le compte : %1")
                          .arg(query.lastError().text());
        return false;
    }

    account.id = query.lastInsertId().toInt();
    return true;
}

bool AccountRepository::update(const Account &account)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "UPDATE accounts "
        "SET name = :name, type = :type, initial_balance = :initial_balance, "
        "    currency = :currency, color = :color, position = :position "
        "WHERE id = :id"));
    query.bindValue(QStringLiteral(":name"), account.name);
    query.bindValue(QStringLiteral(":type"), toString(account.type));
    query.bindValue(QStringLiteral(":initial_balance"), account.initialBalance);
    query.bindValue(QStringLiteral(":currency"), account.currency);
    query.bindValue(QStringLiteral(":color"), account.color);
    query.bindValue(QStringLiteral(":position"), account.position);
    query.bindValue(QStringLiteral(":id"), account.id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de modifier le compte : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Compte introuvable (id %1).").arg(account.id);
        return false;
    }

    return true;
}

bool AccountRepository::remove(int id)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("DELETE FROM accounts WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de supprimer le compte : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Compte introuvable (id %1).").arg(id);
        return false;
    }

    return true;
}

bool AccountRepository::findById(int id, Account &out) const
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, name, type, initial_balance, currency, color, position "
        "FROM accounts WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture du compte : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (!query.next()) {
        m_lastError = QStringLiteral("Compte introuvable (id %1).").arg(id);
        return false;
    }

    out = accountFromQuery(query);
    return true;
}

QList<Account> AccountRepository::findAll() const
{
    m_lastError.clear();
    QList<Account> result;
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, name, type, initial_balance, currency, color, position "
        "FROM accounts ORDER BY position ASC, id ASC"));

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture des comptes : %1")
                          .arg(query.lastError().text());
        return result;
    }

    while (query.next()) {
        result.append(accountFromQuery(query));
    }
    return result;
}

bool AccountRepository::updatePositions(const QList<int> &orderedIds)
{
    m_lastError.clear();
    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction de réorganisation.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral("UPDATE accounts SET position = :position WHERE id = :id"));

    for (int i = 0; i < orderedIds.size(); ++i) {
        query.bindValue(QStringLiteral(":position"), i);
        query.bindValue(QStringLiteral(":id"), orderedIds.at(i));
        if (!query.exec()) {
            m_lastError = QStringLiteral("Impossible de réorganiser les comptes : %1")
                              .arg(query.lastError().text());
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider la réorganisation des comptes : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    return true;
}

QString AccountRepository::lastError() const
{
    return m_lastError;
}
