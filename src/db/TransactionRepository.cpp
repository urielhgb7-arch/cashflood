/**
 * @file TransactionRepository.cpp
 * @brief Implémentation des requêtes préparées SQLite pour la table transactions.
 * @author Groupe 08
 */

#include "db/TransactionRepository.h"

#include "db/DatabaseManager.h"

#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

namespace {

Transaction transactionFromQuery(const QSqlQuery &query)
{
    Transaction tx;
    tx.id = query.value(0).toInt();
    tx.accountId = query.value(1).toInt();
    tx.categoryId = query.value(2).toInt();
    tx.kind = transactionKindFromString(query.value(3).toString());
    tx.amount = query.value(4).toLongLong();
    tx.date = QDate::fromString(query.value(5).toString(), Qt::ISODate);
    tx.description = query.value(6).toString();
    tx.recurringId = query.value(7).isNull() ? 0 : query.value(7).toInt();
    tx.isTransfer = (query.value(8).toInt() != 0);
    return tx;
}

} // namespace

TransactionRepository::TransactionRepository(DatabaseManager &dbManager)
    : m_dbManager(dbManager)
{
}

bool TransactionRepository::insert(Transaction &transaction)
{
    m_lastError.clear();
    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction d'insertion.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT INTO transactions "
        "(account_id, category_id, kind, amount, date, description, recurring_id, is_transfer) "
        "VALUES (:account_id, :category_id, :kind, :amount, :date, :description, :recurring_id, :is_transfer)"));
    query.bindValue(QStringLiteral(":account_id"), transaction.accountId);
    query.bindValue(QStringLiteral(":category_id"), transaction.categoryId);
    query.bindValue(QStringLiteral(":kind"), toString(transaction.kind));
    query.bindValue(QStringLiteral(":amount"), transaction.amount);
    query.bindValue(QStringLiteral(":date"), transaction.date.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":description"), transaction.description);
    query.bindValue(QStringLiteral(":recurring_id"),
                    transaction.recurringId > 0 ? QVariant(transaction.recurringId)
                                                : QVariant(QVariant::Int));
    query.bindValue(QStringLiteral(":is_transfer"), transaction.isTransfer ? 1 : 0);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible d'insérer la transaction : %1")
                          .arg(query.lastError().text());
        db.rollback();
        return false;
    }

    const int newId = query.lastInsertId().toInt();
    if (!transaction.tagIds.isEmpty() && !replaceTagIds(newId, transaction.tagIds)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider la transaction : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    transaction.id = newId;
    return true;
}

bool TransactionRepository::insertMany(const QList<Transaction> &transactions)
{
    m_lastError.clear();
    if (transactions.isEmpty()) {
        return true;
    }

    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction d'import en lot.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT INTO transactions "
        "(account_id, category_id, kind, amount, date, description, recurring_id, is_transfer) "
        "VALUES (:account_id, :category_id, :kind, :amount, :date, :description, :recurring_id, :is_transfer)"));

    for (const Transaction &tx : transactions) {
        query.bindValue(QStringLiteral(":account_id"), tx.accountId);
        query.bindValue(QStringLiteral(":category_id"), tx.categoryId);
        query.bindValue(QStringLiteral(":kind"), toString(tx.kind));
        query.bindValue(QStringLiteral(":amount"), tx.amount);
        query.bindValue(QStringLiteral(":date"), tx.date.toString(Qt::ISODate));
        query.bindValue(QStringLiteral(":description"), tx.description);
        query.bindValue(QStringLiteral(":recurring_id"),
                        tx.recurringId > 0 ? QVariant(tx.recurringId)
                                           : QVariant(QVariant::Int));
        query.bindValue(QStringLiteral(":is_transfer"), tx.isTransfer ? 1 : 0);

        if (!query.exec()) {
            m_lastError = QStringLiteral("Échec de l'insertion en lot : %1")
                              .arg(query.lastError().text());
            db.rollback();
            return false;
        }

        if (!tx.tagIds.isEmpty()) {
            const int newId = query.lastInsertId().toInt();
            if (!replaceTagIds(newId, tx.tagIds)) {
                db.rollback();
                return false;
            }
        }
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider l'import en lot : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    return true;
}

bool TransactionRepository::update(const Transaction &transaction)
{
    m_lastError.clear();
    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction de mise à jour.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "UPDATE transactions "
        "SET account_id = :account_id, category_id = :category_id, kind = :kind, "
        "    amount = :amount, date = :date, description = :description, "
        "    recurring_id = :recurring_id, is_transfer = :is_transfer "
        "WHERE id = :id"));
    query.bindValue(QStringLiteral(":account_id"), transaction.accountId);
    query.bindValue(QStringLiteral(":category_id"), transaction.categoryId);
    query.bindValue(QStringLiteral(":kind"), toString(transaction.kind));
    query.bindValue(QStringLiteral(":amount"), transaction.amount);
    query.bindValue(QStringLiteral(":date"), transaction.date.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":description"), transaction.description);
    query.bindValue(QStringLiteral(":recurring_id"),
                    transaction.recurringId > 0 ? QVariant(transaction.recurringId)
                                                : QVariant(QVariant::Int));
    query.bindValue(QStringLiteral(":is_transfer"), transaction.isTransfer ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), transaction.id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de modifier la transaction : %1")
                          .arg(query.lastError().text());
        db.rollback();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Transaction introuvable (id %1).").arg(transaction.id);
        db.rollback();
        return false;
    }

    if (!replaceTagIds(transaction.id, transaction.tagIds)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider la modification : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    return true;
}

bool TransactionRepository::remove(int id)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("DELETE FROM transactions WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de supprimer la transaction : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Transaction introuvable (id %1).").arg(id);
        return false;
    }

    return true;
}

bool TransactionRepository::removeByAccount(int accountId)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("DELETE FROM transactions WHERE account_id = :accountId"));
    query.bindValue(QStringLiteral(":accountId"), accountId);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de supprimer les transactions du compte : %1")
                          .arg(query.lastError().text());
        return false;
    }

    return true;
}

bool TransactionRepository::findById(int id, Transaction &out) const
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, account_id, category_id, kind, amount, date, description, recurring_id, is_transfer "
        "FROM transactions WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture de la transaction : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (!query.next()) {
        m_lastError = QStringLiteral("Transaction introuvable (id %1).").arg(id);
        return false;
    }

    out = transactionFromQuery(query);
    out.tagIds = loadTagIds(out.id);
    return true;
}

QList<Transaction> TransactionRepository::find(const TransactionFilter &filter) const
{
    m_lastError.clear();
    QList<Transaction> result;

    // Construction explicite des clauses WHERE avec paramètres liés (zéro concaténation de données)
    QStringList clauses;
    if (!filter.text.trimmed().isEmpty()) {
        clauses.append(QStringLiteral("LOWER(t.description) LIKE LOWER(:text)"));
    }
    if (filter.from.isValid()) {
        clauses.append(QStringLiteral("t.date >= :fromDate"));
    }
    if (filter.to.isValid()) {
        clauses.append(QStringLiteral("t.date <= :toDate"));
    }
    if (filter.accountId > 0) {
        clauses.append(QStringLiteral("t.account_id = :accountId"));
    }
    if (filter.categoryId > 0) {
        clauses.append(QStringLiteral("t.category_id = :categoryId"));
    }
    if (filter.kind >= 0) {
        clauses.append(QStringLiteral("t.kind = :kind"));
    }
    if (filter.transferFilter == 0) {
        clauses.append(QStringLiteral("t.is_transfer = 0"));
    } else if (filter.transferFilter == 1) {
        clauses.append(QStringLiteral("t.is_transfer = 1"));
    }
    if (filter.minAmount >= 0) {
        clauses.append(QStringLiteral("t.amount >= :minAmount"));
    }
    if (filter.maxAmount >= 0) {
        clauses.append(QStringLiteral("t.amount <= :maxAmount"));
    }
    if (filter.tagId > 0) {
        clauses.append(QStringLiteral(
            "EXISTS (SELECT 1 FROM transaction_tags tt "
            "WHERE tt.transaction_id = t.id AND tt.tag_id = :tagId)"));
    }

    QString sql = QStringLiteral(
        "SELECT t.id, t.account_id, t.category_id, t.kind, t.amount, t.date, t.description, t.recurring_id, t.is_transfer "
        "FROM transactions t");
    if (!clauses.isEmpty()) {
        sql += QStringLiteral(" WHERE ") + clauses.join(QStringLiteral(" AND "));
    }
    sql += QStringLiteral(" ORDER BY t.date DESC, t.id DESC");

    QSqlQuery query(m_dbManager.database());
    query.prepare(sql);

    if (!filter.text.trimmed().isEmpty()) {
        query.bindValue(QStringLiteral(":text"),
                        QStringLiteral("%%1%").arg(filter.text.trimmed()));
    }
    if (filter.from.isValid()) {
        query.bindValue(QStringLiteral(":fromDate"), filter.from.toString(Qt::ISODate));
    }
    if (filter.to.isValid()) {
        query.bindValue(QStringLiteral(":toDate"), filter.to.toString(Qt::ISODate));
    }
    if (filter.accountId > 0) {
        query.bindValue(QStringLiteral(":accountId"), filter.accountId);
    }
    if (filter.categoryId > 0) {
        query.bindValue(QStringLiteral(":categoryId"), filter.categoryId);
    }
    if (filter.kind >= 0) {
        const TransactionKind kind = (filter.kind == static_cast<int>(TransactionKind::Income))
                                         ? TransactionKind::Income
                                         : TransactionKind::Expense;
        query.bindValue(QStringLiteral(":kind"), toString(kind));
    }
    if (filter.minAmount >= 0) {
        query.bindValue(QStringLiteral(":minAmount"), filter.minAmount);
    }
    if (filter.maxAmount >= 0) {
        query.bindValue(QStringLiteral(":maxAmount"), filter.maxAmount);
    }
    if (filter.tagId > 0) {
        query.bindValue(QStringLiteral(":tagId"), filter.tagId);
    }

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de recherche des transactions : %1")
                          .arg(query.lastError().text());
        return result;
    }

    while (query.next()) {
        Transaction tx = transactionFromQuery(query);
        tx.tagIds = loadTagIds(tx.id);
        result.append(tx);
    }
    return result;
}

qint64 TransactionRepository::total(int accountId, TransactionKind kind) const
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());

    if (accountId > 0) {
        query.prepare(QStringLiteral(
            "SELECT COALESCE(SUM(amount), 0) FROM transactions "
            "WHERE account_id = :accountId AND kind = :kind"));
        query.bindValue(QStringLiteral(":accountId"), accountId);
    } else {
        query.prepare(QStringLiteral(
            "SELECT COALESCE(SUM(amount), 0) FROM transactions WHERE kind = :kind"));
    }
    query.bindValue(QStringLiteral(":kind"), toString(kind));

    if (!query.exec() || !query.next()) {
        m_lastError = QStringLiteral("Erreur de calcul du total des transactions : %1")
                          .arg(query.lastError().text());
        return 0;
    }

    return query.value(0).toLongLong();
}

qint64 TransactionRepository::totalExpenses(const QList<int> &categoryIds,
                                            const QDate &from,
                                            const QDate &to) const
{
    m_lastError.clear();
    if (categoryIds.isEmpty()) {
        return 0;
    }

    // Placeholders nommés :c0, :c1, ... pour éviter toute injection SQL
    QStringList placeholders;
    for (int i = 0; i < categoryIds.size(); ++i) {
        placeholders.append(QStringLiteral(":c%1").arg(i));
    }

    QString sql = QStringLiteral(
        "SELECT COALESCE(SUM(amount), 0) FROM transactions "
        "WHERE kind = 'expense' AND is_transfer = 0 AND category_id IN (%1)")
                      .arg(placeholders.join(QStringLiteral(", ")));
    if (from.isValid()) {
        sql += QStringLiteral(" AND date >= :fromDate");
    }
    if (to.isValid()) {
        sql += QStringLiteral(" AND date <= :toDate");
    }

    QSqlQuery query(m_dbManager.database());
    query.prepare(sql);
    for (int i = 0; i < categoryIds.size(); ++i) {
        query.bindValue(QStringLiteral(":c%1").arg(i), categoryIds.at(i));
    }
    if (from.isValid()) {
        query.bindValue(QStringLiteral(":fromDate"), from.toString(Qt::ISODate));
    }
    if (to.isValid()) {
        query.bindValue(QStringLiteral(":toDate"), to.toString(Qt::ISODate));
    }

    if (!query.exec() || !query.next()) {
        m_lastError = QStringLiteral("Erreur de calcul des dépenses budgétaires : %1")
                          .arg(query.lastError().text());
        return 0;
    }

    return query.value(0).toLongLong();
}

QList<CategoryTotal> TransactionRepository::totalsByCategory(TransactionKind kind,
                                                             const QDate &from,
                                                             const QDate &to,
                                                             int accountId) const
{
    m_lastError.clear();
    QList<CategoryTotal> result;

    QString sql = QStringLiteral(
        "SELECT c.id, c.name, COALESCE(c.color, '#64748B'), COALESCE(SUM(t.amount), 0) AS total "
        "FROM transactions t "
        "INNER JOIN categories c ON c.id = t.category_id "
        "WHERE t.kind = :kind AND t.is_transfer = 0");
    if (from.isValid()) {
        sql += QStringLiteral(" AND t.date >= :fromDate");
    }
    if (to.isValid()) {
        sql += QStringLiteral(" AND t.date <= :toDate");
    }
    if (accountId > 0) {
        sql += QStringLiteral(" AND t.account_id = :accountId");
    }
    sql += QStringLiteral(" GROUP BY c.id, c.name, c.color ORDER BY total DESC, c.name ASC");

    QSqlQuery query(m_dbManager.database());
    query.prepare(sql);
    query.bindValue(QStringLiteral(":kind"), toString(kind));
    if (from.isValid()) {
        query.bindValue(QStringLiteral(":fromDate"), from.toString(Qt::ISODate));
    }
    if (to.isValid()) {
        query.bindValue(QStringLiteral(":toDate"), to.toString(Qt::ISODate));
    }
    if (accountId > 0) {
        query.bindValue(QStringLiteral(":accountId"), accountId);
    }

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur d'agrégation par catégorie : %1")
                          .arg(query.lastError().text());
        return result;
    }

    while (query.next()) {
        CategoryTotal item;
        item.categoryId = query.value(0).toInt();
        item.categoryName = query.value(1).toString();
        item.color = query.value(2).toString();
        item.total = query.value(3).toLongLong();
        result.append(item);
    }
    return result;
}

QList<BalancePoint> TransactionRepository::balanceHistory(int accountId,
                                                          const QDate &from,
                                                          const QDate &to) const
{
    m_lastError.clear();
    QList<BalancePoint> points;
    if (!from.isValid() || !to.isValid() || from > to) {
        return points;
    }

    QSqlDatabase db = m_dbManager.database();

    // Solde initial de référence (un compte précis ou la somme de tous les comptes)
    qint64 initialBalance = 0;
    {
        QSqlQuery initQuery(db);
        if (accountId > 0) {
            initQuery.prepare(QStringLiteral(
                "SELECT COALESCE(initial_balance, 0) FROM accounts WHERE id = :accountId"));
            initQuery.bindValue(QStringLiteral(":accountId"), accountId);
        } else {
            initQuery.prepare(QStringLiteral(
                "SELECT COALESCE(SUM(initial_balance), 0) FROM accounts"));
        }
        if (!initQuery.exec()) {
            m_lastError = QStringLiteral("Erreur de lecture du solde initial : %1")
                              .arg(initQuery.lastError().text());
            return points;
        }
        if (initQuery.next()) {
            initialBalance = initQuery.value(0).toLongLong();
        }
    }

    // Requête préparée unique évaluée à la fin de chaque mois couvert par [from, to]
    QSqlQuery netQuery(db);
    if (accountId > 0) {
        netQuery.prepare(QStringLiteral(
            "SELECT COALESCE(SUM(CASE WHEN kind = 'income' THEN amount ELSE -amount END), 0) "
            "FROM transactions WHERE account_id = :accountId AND date <= :endDate"));
    } else {
        netQuery.prepare(QStringLiteral(
            "SELECT COALESCE(SUM(CASE WHEN kind = 'income' THEN amount ELSE -amount END), 0) "
            "FROM transactions WHERE date <= :endDate"));
    }

    QDate cursor(from.year(), from.month(), 1);
    const QDate lastMonth(to.year(), to.month(), 1);
    while (cursor <= lastMonth) {
        const QDate monthEnd(cursor.year(), cursor.month(), cursor.daysInMonth());
        if (accountId > 0) {
            netQuery.bindValue(QStringLiteral(":accountId"), accountId);
        }
        netQuery.bindValue(QStringLiteral(":endDate"), monthEnd.toString(Qt::ISODate));

        if (!netQuery.exec() || !netQuery.next()) {
            m_lastError = QStringLiteral("Erreur de calcul de l'historique de solde : %1")
                              .arg(netQuery.lastError().text());
            return points;
        }

        BalancePoint point;
        point.date = monthEnd;
        point.balance = initialBalance + netQuery.value(0).toLongLong();
        points.append(point);

        cursor = cursor.addMonths(1);
    }

    return points;
}

QString TransactionRepository::lastError() const
{
    return m_lastError;
}

QList<int> TransactionRepository::loadTagIds(int transactionId) const
{
    QList<int> ids;
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT tag_id FROM transaction_tags WHERE transaction_id = :txId ORDER BY tag_id ASC"));
    query.bindValue(QStringLiteral(":txId"), transactionId);
    if (query.exec()) {
        while (query.next()) {
            ids.append(query.value(0).toInt());
        }
    }
    return ids;
}

bool TransactionRepository::replaceTagIds(int transactionId, const QList<int> &tagIds)
{
    QSqlDatabase db = m_dbManager.database();
    QSqlQuery clearQuery(db);
    clearQuery.prepare(QStringLiteral("DELETE FROM transaction_tags WHERE transaction_id = :txId"));
    clearQuery.bindValue(QStringLiteral(":txId"), transactionId);
    if (!clearQuery.exec()) {
        m_lastError = QStringLiteral("Impossible de mettre à jour les étiquettes : %1")
                          .arg(clearQuery.lastError().text());
        return false;
    }

    QSet<int> uniqueIds;
    QSqlQuery insertQuery(db);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO transaction_tags (transaction_id, tag_id) VALUES (:txId, :tagId)"));

    for (int tagId : tagIds) {
        if (tagId <= 0 || uniqueIds.contains(tagId)) {
            continue;
        }
        uniqueIds.insert(tagId);
        insertQuery.bindValue(QStringLiteral(":txId"), transactionId);
        insertQuery.bindValue(QStringLiteral(":tagId"), tagId);
        if (!insertQuery.exec()) {
            m_lastError = QStringLiteral("Impossible d'associer l'étiquette à la transaction : %1")
                              .arg(insertQuery.lastError().text());
            return false;
        }
    }
    return true;
}
