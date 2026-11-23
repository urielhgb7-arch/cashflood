/**
 * @file RecurringTransactionRepository.cpp
 * @brief Implémentation des requêtes préparées SQLite pour recurring_transactions.
 * @author Groupe 08
 */

#include "db/RecurringTransactionRepository.h"

#include "db/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

RecurringTransaction recurringFromQuery(const QSqlQuery &query)
{
    RecurringTransaction item;
    item.id = query.value(0).toInt();
    item.accountId = query.value(1).toInt();
    item.categoryId = query.value(2).toInt();
    item.kind = transactionKindFromString(query.value(3).toString());
    item.amount = query.value(4).toLongLong();
    item.description = query.value(5).toString();
    item.frequency = recurrenceFrequencyFromString(query.value(6).toString());
    item.nextDue = QDate::fromString(query.value(7).toString(), Qt::ISODate);
    const QString endStr = query.value(8).toString();
    item.endDate = endStr.isEmpty() ? QDate() : QDate::fromString(endStr, Qt::ISODate);
    item.active = (query.value(9).toInt() != 0);
    return item;
}

} // namespace

RecurringTransactionRepository::RecurringTransactionRepository(DatabaseManager &dbManager)
    : m_dbManager(dbManager)
{
}

bool RecurringTransactionRepository::insert(RecurringTransaction &recurring)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "INSERT INTO recurring_transactions "
        "(account_id, category_id, kind, amount, description, frequency, next_due, end_date, active) "
        "VALUES (:account_id, :category_id, :kind, :amount, :description, :frequency, :next_due, :end_date, :active)"));
    query.bindValue(QStringLiteral(":account_id"), recurring.accountId);
    query.bindValue(QStringLiteral(":category_id"), recurring.categoryId);
    query.bindValue(QStringLiteral(":kind"), toString(recurring.kind));
    query.bindValue(QStringLiteral(":amount"), recurring.amount);
    query.bindValue(QStringLiteral(":description"), recurring.description);
    query.bindValue(QStringLiteral(":frequency"), toString(recurring.frequency));
    query.bindValue(QStringLiteral(":next_due"), recurring.nextDue.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":end_date"),
                    recurring.endDate.isValid() ? QVariant(recurring.endDate.toString(Qt::ISODate))
                                                : QVariant(QVariant::String));
    query.bindValue(QStringLiteral(":active"), recurring.active ? 1 : 0);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible d'insérer la transaction récurrente : %1")
                          .arg(query.lastError().text());
        return false;
    }

    recurring.id = query.lastInsertId().toInt();
    return true;
}

bool RecurringTransactionRepository::update(const RecurringTransaction &recurring)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "UPDATE recurring_transactions "
        "SET account_id = :account_id, category_id = :category_id, kind = :kind, "
        "    amount = :amount, description = :description, frequency = :frequency, "
        "    next_due = :next_due, end_date = :end_date, active = :active "
        "WHERE id = :id"));
    query.bindValue(QStringLiteral(":account_id"), recurring.accountId);
    query.bindValue(QStringLiteral(":category_id"), recurring.categoryId);
    query.bindValue(QStringLiteral(":kind"), toString(recurring.kind));
    query.bindValue(QStringLiteral(":amount"), recurring.amount);
    query.bindValue(QStringLiteral(":description"), recurring.description);
    query.bindValue(QStringLiteral(":frequency"), toString(recurring.frequency));
    query.bindValue(QStringLiteral(":next_due"), recurring.nextDue.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":end_date"),
                    recurring.endDate.isValid() ? QVariant(recurring.endDate.toString(Qt::ISODate))
                                                : QVariant(QVariant::String));
    query.bindValue(QStringLiteral(":active"), recurring.active ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), recurring.id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de modifier la transaction récurrente : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Récurrence introuvable (id %1).").arg(recurring.id);
        return false;
    }

    return true;
}

bool RecurringTransactionRepository::remove(int id)
{
    m_lastError.clear();
    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction de suppression de récurrence.");
        return false;
    }

    // Détache les transactions déjà générées afin de préserver l'historique financier
    QSqlQuery detachQuery(db);
    detachQuery.prepare(QStringLiteral(
        "UPDATE transactions SET recurring_id = NULL WHERE recurring_id = :id"));
    detachQuery.bindValue(QStringLiteral(":id"), id);
    if (!detachQuery.exec()) {
        m_lastError = QStringLiteral("Impossible de détacher les transactions générées : %1")
                          .arg(detachQuery.lastError().text());
        db.rollback();
        return false;
    }

    QSqlQuery delQuery(db);
    delQuery.prepare(QStringLiteral("DELETE FROM recurring_transactions WHERE id = :id"));
    delQuery.bindValue(QStringLiteral(":id"), id);
    if (!delQuery.exec()) {
        m_lastError = QStringLiteral("Impossible de supprimer la récurrence : %1")
                          .arg(delQuery.lastError().text());
        db.rollback();
        return false;
    }

    if (delQuery.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Récurrence introuvable (id %1).").arg(id);
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider la suppression de récurrence : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    return true;
}

bool RecurringTransactionRepository::findById(int id, RecurringTransaction &out) const
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, account_id, category_id, kind, amount, description, frequency, next_due, end_date, active "
        "FROM recurring_transactions WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture de la récurrence : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (!query.next()) {
        m_lastError = QStringLiteral("Récurrence introuvable (id %1).").arg(id);
        return false;
    }

    out = recurringFromQuery(query);
    return true;
}

QList<RecurringTransaction> RecurringTransactionRepository::findAll() const
{
    m_lastError.clear();
    QList<RecurringTransaction> result;
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, account_id, category_id, kind, amount, description, frequency, next_due, end_date, active "
        "FROM recurring_transactions ORDER BY next_due ASC, id ASC"));

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture des récurrences : %1")
                          .arg(query.lastError().text());
        return result;
    }

    while (query.next()) {
        result.append(recurringFromQuery(query));
    }
    return result;
}

QList<RecurringTransaction> RecurringTransactionRepository::findDue(const QDate &today) const
{
    m_lastError.clear();
    QList<RecurringTransaction> result;
    if (!today.isValid()) {
        return result;
    }

    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, account_id, category_id, kind, amount, description, frequency, next_due, end_date, active "
        "FROM recurring_transactions "
        "WHERE active = 1 "
        "  AND next_due <= :today "
        "  AND (end_date IS NULL OR end_date = '' OR next_due <= end_date) "
        "ORDER BY next_due ASC, id ASC"));
    query.bindValue(QStringLiteral(":today"), today.toString(Qt::ISODate));

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture des échéances dues : %1")
                          .arg(query.lastError().text());
        return result;
    }

    while (query.next()) {
        result.append(recurringFromQuery(query));
    }
    return result;
}

QString RecurringTransactionRepository::lastError() const
{
    return m_lastError;
}
