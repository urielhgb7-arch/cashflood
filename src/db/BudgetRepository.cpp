/**
 * @file BudgetRepository.cpp
 * @brief Implémentation des requêtes préparées SQLite pour budgets et budget_categories.
 * @author Groupe 08
 */

#include "db/BudgetRepository.h"

#include "db/DatabaseManager.h"

#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

Budget budgetFromQuery(const QSqlQuery &query)
{
    Budget budget;
    budget.id = query.value(0).toInt();
    budget.name = query.value(1).toString();
    budget.limitAmount = query.value(2).toLongLong();
    budget.period = budgetPeriodFromString(query.value(3).toString());
    budget.startDate = QDate::fromString(query.value(4).toString(), Qt::ISODate);
    budget.active = (query.value(5).toInt() != 0);
    return budget;
}

} // namespace

BudgetRepository::BudgetRepository(DatabaseManager &dbManager)
    : m_dbManager(dbManager)
{
}

bool BudgetRepository::insert(Budget &budget)
{
    m_lastError.clear();
    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction de création du budget.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT INTO budgets (name, limit_amount, period, start_date, active) "
        "VALUES (:name, :limit_amount, :period, :start_date, :active)"));
    query.bindValue(QStringLiteral(":name"), budget.name);
    query.bindValue(QStringLiteral(":limit_amount"), budget.limitAmount);
    query.bindValue(QStringLiteral(":period"), toString(budget.period));
    query.bindValue(QStringLiteral(":start_date"), budget.startDate.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":active"), budget.active ? 1 : 0);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible d'insérer le budget : %1")
                          .arg(query.lastError().text());
        db.rollback();
        return false;
    }

    const int newId = query.lastInsertId().toInt();
    if (!saveCategoryIds(newId, budget.categoryIds)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider le budget : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    budget.id = newId;
    return true;
}

bool BudgetRepository::update(const Budget &budget)
{
    m_lastError.clear();
    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction de mise à jour du budget.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "UPDATE budgets "
        "SET name = :name, limit_amount = :limit_amount, period = :period, "
        "    start_date = :start_date, active = :active "
        "WHERE id = :id"));
    query.bindValue(QStringLiteral(":name"), budget.name);
    query.bindValue(QStringLiteral(":limit_amount"), budget.limitAmount);
    query.bindValue(QStringLiteral(":period"), toString(budget.period));
    query.bindValue(QStringLiteral(":start_date"), budget.startDate.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":active"), budget.active ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), budget.id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de modifier le budget : %1")
                          .arg(query.lastError().text());
        db.rollback();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Budget introuvable (id %1).").arg(budget.id);
        db.rollback();
        return false;
    }

    if (!saveCategoryIds(budget.id, budget.categoryIds)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider la modification du budget : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    return true;
}

bool BudgetRepository::remove(int id)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("DELETE FROM budgets WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de supprimer le budget : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Budget introuvable (id %1).").arg(id);
        return false;
    }

    return true;
}

bool BudgetRepository::findById(int id, Budget &out) const
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, name, limit_amount, period, start_date, active "
        "FROM budgets WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture du budget : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (!query.next()) {
        m_lastError = QStringLiteral("Budget introuvable (id %1).").arg(id);
        return false;
    }

    out = budgetFromQuery(query);
    out.categoryIds = loadCategoryIds(out.id);
    return true;
}

QList<Budget> BudgetRepository::findAll() const
{
    m_lastError.clear();
    QList<Budget> result;
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, name, limit_amount, period, start_date, active "
        "FROM budgets ORDER BY id ASC"));

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture des budgets : %1")
                          .arg(query.lastError().text());
        return result;
    }

    while (query.next()) {
        Budget budget = budgetFromQuery(query);
        budget.categoryIds = loadCategoryIds(budget.id);
        result.append(budget);
    }
    return result;
}

QString BudgetRepository::lastError() const
{
    return m_lastError;
}

QList<int> BudgetRepository::loadCategoryIds(int budgetId) const
{
    QList<int> ids;
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT category_id FROM budget_categories WHERE budget_id = :budgetId ORDER BY category_id ASC"));
    query.bindValue(QStringLiteral(":budgetId"), budgetId);
    if (query.exec()) {
        while (query.next()) {
            ids.append(query.value(0).toInt());
        }
    }
    return ids;
}

bool BudgetRepository::saveCategoryIds(int budgetId, const QList<int> &categoryIds)
{
    QSqlDatabase db = m_dbManager.database();
    QSqlQuery clearQuery(db);
    clearQuery.prepare(QStringLiteral("DELETE FROM budget_categories WHERE budget_id = :budgetId"));
    clearQuery.bindValue(QStringLiteral(":budgetId"), budgetId);
    if (!clearQuery.exec()) {
        m_lastError = QStringLiteral("Impossible de réinitialiser les catégories du budget : %1")
                          .arg(clearQuery.lastError().text());
        return false;
    }

    QSet<int> uniqueIds;
    QSqlQuery insertQuery(db);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO budget_categories (budget_id, category_id) VALUES (:budgetId, :catId)"));

    for (int catId : categoryIds) {
        if (catId <= 0 || uniqueIds.contains(catId)) {
            continue;
        }
        uniqueIds.insert(catId);
        insertQuery.bindValue(QStringLiteral(":budgetId"), budgetId);
        insertQuery.bindValue(QStringLiteral(":catId"), catId);
        if (!insertQuery.exec()) {
            m_lastError = QStringLiteral("Impossible de lier la catégorie au budget : %1")
                              .arg(insertQuery.lastError().text());
            return false;
        }
    }
    return true;
}
