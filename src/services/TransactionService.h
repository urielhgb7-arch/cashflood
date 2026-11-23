/**
 * @file TransactionService.h
 * @brief Logique métier des transactions : validation, recherche et déclenchement d'alertes budgétaires (F1, F5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_TRANSACTIONSERVICE_H
#define CASHFLOOD_SERVICES_TRANSACTIONSERVICE_H

#include "models/Transaction.h"
#include "models/TransactionFilter.h"

#include <QList>
#include <QObject>
#include <QString>

class AccountRepository;
class BudgetService;
class CategoryRepository;
class TransactionRepository;

/**
 * @brief Valide toutes les règles métier avant écriture dans TransactionRepository
 *        et notifie les budgets concernés lors d'une dépense.
 */
class TransactionService : public QObject
{
    Q_OBJECT

public:
    TransactionService(TransactionRepository &transactionRepo,
                       AccountRepository &accountRepo,
                       CategoryRepository &categoryRepo,
                       BudgetService *budgetService = nullptr,
                       QObject *parent = nullptr);

    bool add(Transaction &transaction);
    bool update(const Transaction &transaction);
    bool remove(int id);
    bool findById(int id, Transaction &out) const;
    QList<Transaction> search(const TransactionFilter &filter = TransactionFilter()) const;
    QString lastError() const;

    /**
     * @brief Permet aux services annexes (ex. ImportExportService) de signaler un lot ajouté.
     */
    void notifyExternalChange();

signals:
    void transactionsChanged();

private:
    bool validate(const Transaction &transaction) const;

    TransactionRepository &m_transactionRepo;
    AccountRepository &m_accountRepo;
    CategoryRepository &m_categoryRepo;
    BudgetService *m_budgetService = nullptr;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_TRANSACTIONSERVICE_H
