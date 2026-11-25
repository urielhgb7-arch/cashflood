/**
 * @file DebtRepository.cpp
 * @brief Implémentation SQLite CRUD pour la table debts.
 * @author Groupe 08
 */

#include "db/DebtRepository.h"

#include "db/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

Debt readDebtRow(const QSqlQuery &q)
{
    Debt d;
    d.id = q.value(0).toInt();
    d.title = q.value(1).toString();
    d.counterparty = q.value(2).toString();
    d.kind = debtKindFromString(q.value(3).toString());
    d.totalAmount = q.value(4).toLongLong();
    d.paidAmount = q.value(5).toLongLong();
    d.createdDate = QDate::fromString(q.value(6).toString(), Qt::ISODate);
    d.dueDate = QDate::fromString(q.value(7).toString(), Qt::ISODate);
    d.notes = q.value(8).toString();
    return d;
}

} // namespace

DebtRepository::DebtRepository(DatabaseManager &dbManager)
    : m_dbManager(dbManager)
{
}

bool DebtRepository::insert(Debt &debt)
{
    m_lastError.clear();
    QSqlQuery q(m_dbManager.database());
    q.prepare(QStringLiteral(
        "INSERT INTO debts (title, counterparty, kind, total_amount, paid_amount, created_date, due_date, notes) "
        "VALUES (:title, :cp, :kind, :total, :paid, :created, :due, :notes)"));
    q.bindValue(QStringLiteral(":title"), debt.title);
    q.bindValue(QStringLiteral(":cp"), debt.counterparty);
    q.bindValue(QStringLiteral(":kind"), toString(debt.kind));
    q.bindValue(QStringLiteral(":total"), debt.totalAmount);
    q.bindValue(QStringLiteral(":paid"), debt.paidAmount);
    q.bindValue(QStringLiteral(":created"),
                (debt.createdDate.isValid() ? debt.createdDate : QDate::currentDate()).toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":due"),
                debt.dueDate.isValid() ? QVariant(debt.dueDate.toString(Qt::ISODate))
                                       : QVariant(QVariant::String));
    q.bindValue(QStringLiteral(":notes"), debt.notes);

    if (!q.exec()) {
        m_lastError = QStringLiteral("Erreur lors de l'ajout de la dette : %1").arg(q.lastError().text());
        return false;
    }

    debt.id = q.lastInsertId().toInt();
    return true;
}

bool DebtRepository::update(const Debt &debt)
{
    m_lastError.clear();
    QSqlQuery q(m_dbManager.database());
    q.prepare(QStringLiteral(
        "UPDATE debts "
        "SET title = :title, counterparty = :cp, kind = :kind, total_amount = :total, "
        "    paid_amount = :paid, created_date = :created, due_date = :due, notes = :notes "
        "WHERE id = :id"));
    q.bindValue(QStringLiteral(":title"), debt.title);
    q.bindValue(QStringLiteral(":cp"), debt.counterparty);
    q.bindValue(QStringLiteral(":kind"), toString(debt.kind));
    q.bindValue(QStringLiteral(":total"), debt.totalAmount);
    q.bindValue(QStringLiteral(":paid"), debt.paidAmount);
    q.bindValue(QStringLiteral(":created"),
                (debt.createdDate.isValid() ? debt.createdDate : QDate::currentDate()).toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":due"),
                debt.dueDate.isValid() ? QVariant(debt.dueDate.toString(Qt::ISODate))
                                       : QVariant(QVariant::String));
    q.bindValue(QStringLiteral(":notes"), debt.notes);
    q.bindValue(QStringLiteral(":id"), debt.id);

    if (!q.exec()) {
        m_lastError = QStringLiteral("Erreur lors de la mise à jour de la dette : %1").arg(q.lastError().text());
        return false;
    }

    if (q.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Aucune dette trouvée avec l'identifiant %1.").arg(debt.id);
        return false;
    }
    return true;
}

bool DebtRepository::remove(int id)
{
    m_lastError.clear();
    QSqlQuery q(m_dbManager.database());
    q.prepare(QStringLiteral("DELETE FROM debts WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = QStringLiteral("Erreur lors de la suppression de la dette : %1").arg(q.lastError().text());
        return false;
    }
    if (q.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Aucune dette trouvée avec l'identifiant %1.").arg(id);
        return false;
    }
    return true;
}

bool DebtRepository::findById(int id, Debt &out) const
{
    m_lastError.clear();
    QSqlQuery q(m_dbManager.database());
    q.prepare(QStringLiteral(
        "SELECT id, title, counterparty, kind, total_amount, paid_amount, created_date, due_date, notes "
        "FROM debts WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec() || !q.next()) {
        m_lastError = QStringLiteral("Dette introuvable (%1).").arg(id);
        return false;
    }
    out = readDebtRow(q);
    return true;
}

QList<Debt> DebtRepository::findAll() const
{
    m_lastError.clear();
    QList<Debt> list;
    QSqlQuery q(m_dbManager.database());
    const QString sql = QStringLiteral(
        "SELECT id, title, counterparty, kind, total_amount, paid_amount, created_date, due_date, notes "
        "FROM debts "
        "ORDER BY (paid_amount >= total_amount) ASC, "
        "         CASE WHEN due_date IS NULL OR due_date = '' THEN 1 ELSE 0 END ASC, "
        "         due_date ASC, id DESC");
    if (!q.exec(sql)) {
        m_lastError = QStringLiteral("Erreur lors de la lecture des dettes : %1").arg(q.lastError().text());
        return list;
    }
    while (q.next()) {
        list.append(readDebtRow(q));
    }
    return list;
}

QString DebtRepository::lastError() const
{
    return m_lastError;
}
