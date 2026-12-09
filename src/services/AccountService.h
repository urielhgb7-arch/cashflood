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
    qint64 rawBalanceOf(int accountId) const;
    qint64 deficitOf(int accountId) const;
    qint64 totalBalance() const;
    qint64 rawTotalBalance() const;
    qint64 totalDeficit() const;

    /**
     * @brief Vérifie qu'un compte possède assez de disponible pour une dépense sans passer sous 0.
     * @param accountId Identifiant du compte débité.
     * @param expenseAmount Montant de la dépense envisagée.
     * @param ignoreTransactionId Identifiant d'une opération existante en cours de modification.
     * @param availableOut Si non nul, reçoit le disponible réel avant la dépense.
     * @return true si le compte reste supérieur ou égal à zéro après la dépense.
     */
    bool canAfford(int accountId,
                   qint64 expenseAmount,
                   int ignoreTransactionId = 0,
                   qint64 *availableOut = nullptr) const;
    QString lastError() const;

signals:
    void accountsChanged();

private:
    AccountRepository &m_accountRepo;
    TransactionRepository &m_transactionRepo;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_ACCOUNTSERVICE_H
