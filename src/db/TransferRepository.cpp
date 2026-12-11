/**
 * @file TransferRepository.cpp
 * @brief Implémentation des requêtes SQLite préparées sur recurring_transfers.
 * @author Groupe 08
 */

#include "db/TransferRepository.h"

#include "db/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

RecurringTransfer transferFromQuery(const QSqlQuery &q)
{
    RecurringTransfer t;
    t.id = q.value(0).toInt();
    t.fromAccountId = q.value(1).toInt();
    t.toAccountId = q.value(2).toInt();
    t.amount = q.value(3).toLongLong();
    t.description = q.value(4).toString();
    t.frequency = recurrenceFrequencyFromString(q.value(5).toString());
    t.nextDue = QDate::fromString(q.value(6).toString(), Qt::ISODate);
    const QString endStr = q.value(7).toString();
    t.endDate = endStr.isEmpty() ? QDate() : QDate::fromString(endStr, Qt::ISODate);
    t.active = (q.value(8).toInt() != 0);
    return t;
}

} // namespace

TransferRepository::TransferRepository(DatabaseManager &dbManager)
    : m_dbManager(dbManager)
{
}

bool TransferRepository::insert(RecurringTransfer &transfer)
{
    m_lastError.clear();
    QSqlQuery q(m_dbManager.database());
    q.prepare(QStringLiteral(
        "INSERT INTO recurring_transfers "
        "(from_account_id, to_account_id, amount, description, frequency, next_due, end_date, active) "
        "VALUES (:from_id, :to_id, :amount, :description, :frequency, :next_due, :end_date, :active)"));
    q.bindValue(QStringLiteral(":from_id"), transfer.fromAccountId);
    q.bindValue(QStringLiteral(":to_id"), transfer.toAccountId);
    q.bindValue(QStringLiteral(":amount"), transfer.amount);
    q.bindValue(QStringLiteral(":description"), transfer.description);
    q.bindValue(QStringLiteral(":frequency"), toString(transfer.frequency));
    q.bindValue(QStringLiteral(":next_due"), transfer.nextDue.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":end_date"),
                transfer.endDate.isValid() ? QVariant(transfer.endDate.toString(Qt::ISODate))
                                           : QVariant(QVariant::String));
    q.bindValue(QStringLiteral(":active"), transfer.active ? 1 : 0);

    if (!q.exec()) {
        m_lastError = QStringLiteral("Impossible de créer le transfert automatique : %1").arg(q.lastError().text());
        return false;
    }
    transfer.id = q.lastInsertId().toInt();
    return true;
}

bool TransferRepository::update(const RecurringTransfer &transfer)
{
    m_lastError.clear();
    QSqlQuery q(m_dbManager.database());
    q.prepare(QStringLiteral(
        "UPDATE recurring_transfers "
        "SET from_account_id = :from_id, to_account_id = :to_id, amount = :amount, "
        "    description = :description, frequency = :frequency, next_due = :next_due, "
        "    end_date = :end_date, active = :active "
        "WHERE id = :id"));
    q.bindValue(QStringLiteral(":from_id"), transfer.fromAccountId);
    q.bindValue(QStringLiteral(":to_id"), transfer.toAccountId);
    q.bindValue(QStringLiteral(":amount"), transfer.amount);
    q.bindValue(QStringLiteral(":description"), transfer.description);
    q.bindValue(QStringLiteral(":frequency"), toString(transfer.frequency));
    q.bindValue(QStringLiteral(":next_due"), transfer.nextDue.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":end_date"),
                transfer.endDate.isValid() ? QVariant(transfer.endDate.toString(Qt::ISODate))
                                           : QVariant(QVariant::String));
    q.bindValue(QStringLiteral(":active"), transfer.active ? 1 : 0);
    q.bindValue(QStringLiteral(":id"), transfer.id);

    if (!q.exec()) {
        m_lastError = QStringLiteral("Impossible de modifier le transfert automatique : %1").arg(q.lastError().text());
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool TransferRepository::remove(int id)
{
    m_lastError.clear();
    QSqlQuery q(m_dbManager.database());
    q.prepare(QStringLiteral("DELETE FROM recurring_transfers WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = QStringLiteral("Impossible de supprimer le transfert automatique : %1").arg(q.lastError().text());
        return false;
    }
    return q.numRowsAffected() > 0;
}

QList<RecurringTransfer> TransferRepository::findAll() const
{
    m_lastError.clear();
    QList<RecurringTransfer> out;
    QSqlQuery q(m_dbManager.database());
    q.prepare(QStringLiteral(
        "SELECT id, from_account_id, to_account_id, amount, description, frequency, next_due, end_date, active "
        "FROM recurring_transfers ORDER BY active DESC, next_due ASC, id ASC"));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return out;
    }
    while (q.next()) {
        out.append(transferFromQuery(q));
    }
    return out;
}

QList<RecurringTransfer> TransferRepository::findDue(const QDate &onOrBefore) const
{
    m_lastError.clear();
    QList<RecurringTransfer> out;
    QSqlQuery q(m_dbManager.database());
    q.prepare(QStringLiteral(
        "SELECT id, from_account_id, to_account_id, amount, description, frequency, next_due, end_date, active "
        "FROM recurring_transfers "
        "WHERE active = 1 AND next_due <= :due "
        "ORDER BY next_due ASC, id ASC"));
    q.bindValue(QStringLiteral(":due"), onOrBefore.toString(Qt::ISODate));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return out;
    }
    while (q.next()) {
        out.append(transferFromQuery(q));
    }
    return out;
}

QString TransferRepository::lastError() const
{
    return m_lastError;
}
