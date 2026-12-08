/**
 * @file TransactionRepository.h
 * @brief Accès SQLite complet pour les transactions, filtres multicritères et agrégations (F1, F4, F5, B2, B3).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_TRANSACTIONREPOSITORY_H
#define CASHFLOOD_DB_TRANSACTIONREPOSITORY_H

#include "models/BalancePoint.h"
#include "models/CategoryTotal.h"
#include "models/Transaction.h"
#include "models/TransactionFilter.h"

#include <QDate>
#include <QList>
#include <QString>

class DatabaseManager;

/**
 * @brief Isole toutes les requêtes SQL portant sur la table transactions :
 *        CRUD, insertion atomique en lot, recherche multicritère paramétrée et agrégats statistiques.
 */
class TransactionRepository
{
public:
    explicit TransactionRepository(DatabaseManager &dbManager);

    bool insert(Transaction &transaction);
    bool insertMany(const QList<Transaction> &transactions);
    bool update(const Transaction &transaction);
    bool remove(int id);
    bool removeByAccount(int accountId);
    bool findById(int id, Transaction &out) const;
    QList<Transaction> find(const TransactionFilter &filter = TransactionFilter()) const;

    /**
     * @brief Calcule la somme des transactions d'un sens donné pour un compte (ou tous si accountId == 0).
     */
    qint64 total(int accountId, TransactionKind kind) const;

    /**
     * @brief Calcule la somme des dépenses pour un ensemble de catégories sur [from, to] inclus.
     */
    qint64 totalExpenses(const QList<int> &categoryIds, const QDate &from, const QDate &to) const;

    /**
     * @brief Agrège les montants par catégorie sur [from, to] inclus, triés par total décroissant.
     * @param accountId Identifiant du compte à isoler (0 = tous les comptes).
     */
    QList<CategoryTotal> totalsByCategory(TransactionKind kind,
                                          const QDate &from,
                                          const QDate &to,
                                          int accountId = 0) const;

    /**
     * @brief Calcule le solde en fin de chaque mois compris entre from et to inclus.
     * @param accountId Identifiant du compte (0 = somme consolidée de tous les comptes).
     */
    QList<BalancePoint> balanceHistory(int accountId, const QDate &from, const QDate &to) const;

    QString lastError() const;

private:
    QList<int> loadTagIds(int transactionId) const;
    bool replaceTagIds(int transactionId, const QList<int> &tagIds);

    DatabaseManager &m_dbManager;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_DB_TRANSACTIONREPOSITORY_H
