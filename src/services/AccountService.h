/**
 * @file AccountService.h
 * @brief Logique métier des comptes : validation, calcul de solde et réorganisation (F2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_ACCOUNTSERVICE_H
#define CASHFLOOD_SERVICES_ACCOUNTSERVICE_H

#include "models/Account.h"

#include <QList>
#include <QObject>
#include <QString>

class AccountRepository;
class TransactionRepository;

/**
 * @brief Orchestre la gestion des comptes financiers et le calcul exact des soldes en entiers.
 */
class AccountService : public QObject
{
    Q_OBJECT

public:
    AccountService(AccountRepository &accountRepo,
                   TransactionRepository &transactionRepo,
                   QObject *parent = nullptr);

    bool create(Account &account);
    bool update(const Account &account);

    /**
     * @brief Supprime un compte. Si deleteTransactions vaut false et que le compte possède
     *        encore des transactions, l'opération est refusée avec un message explicite.
     */
    bool remove(int id, bool deleteTransactions = false);

    bool reorder(const QList<int> &orderedIds);
    QList<Account> findAll() const;
    bool findById(int id, Account &out) const;
    qint64 balanceOf(int accountId) const;
    qint64 totalBalance() const;
    QString lastError() const;

signals:
    void accountsChanged();

private:
    AccountRepository &m_accountRepo;
    TransactionRepository &m_transactionRepo;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_ACCOUNTSERVICE_H
