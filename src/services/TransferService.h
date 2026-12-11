/**
 * @file TransferService.h
 * @brief Logique métier des transferts manuels et virements automatiques entre comptes.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_TRANSFERSERVICE_H
#define CASHFLOOD_SERVICES_TRANSFERSERVICE_H

#include "models/RecurringTransfer.h"

#include <QDate>
#include <QList>
#include <QObject>
#include <QString>

class AccountRepository;
class AccountService;
class DatabaseManager;
class TransactionRepository;
class TransactionService;
class TransferRepository;

/**
 * @brief Orchestre les virements atomiques compte à compte (manuels et automatiques)
 *        en garantissant la règle de solde non-négatif sur le compte source.
 */
class TransferService : public QObject
{
    Q_OBJECT

public:
    TransferService(DatabaseManager &dbManager,
                    TransferRepository &transferRepo,
                    AccountRepository &accountRepo,
                    TransactionRepository &transactionRepo,
                    AccountService &accountService,
                    TransactionService &transactionService,
                    QObject *parent = nullptr);

    /**
     * @brief Exécute immédiatement un transfert atomique entre deux comptes distincts.
     * @param fromAccountId Identifiant du compte débité.
     * @param toAccountId Identifiant du compte crédité.
     * @param amount Montant entier strictement positif.
     * @param date Date de l'opération.
     * @param description Motif ou libellé optionnel.
     * @return true si les deux écritures SQLite ont été validées atomiquement.
     */
    bool executeTransfer(int fromAccountId,
                         int toAccountId,
                         qint64 amount,
                         const QDate &date,
                         const QString &description);

    /** @brief Enregistre un virement automatique périodique. */
    bool createAutoTransfer(RecurringTransfer &transfer);
    /** @brief Met à jour un virement automatique existant. */
    bool updateAutoTransfer(const RecurringTransfer &transfer);
    /** @brief Supprime un virement automatique planifié. */
    bool removeAutoTransfer(int id);
    /** @brief Liste tous les virements automatiques configurés. */
    QList<RecurringTransfer> findAllAutoTransfers() const;

    /**
     * @brief Exécute tous les virements automatiques arrivés à échéance jusqu'à today inclus.
     * @return Nombre de virements effectivement exécutés.
     */
    int generateDue(const QDate &today = QDate::currentDate());

    /** @brief Retourne la dernière erreur métier ou SQLite survenue. */
    QString lastError() const;

signals:
    void transfersChanged();
    void autoTransfersGenerated(int count);

private:
    bool validateAutoTransfer(const RecurringTransfer &transfer) const;

    DatabaseManager &m_dbManager;
    TransferRepository &m_transferRepo;
    AccountRepository &m_accountRepo;
    TransactionRepository &m_transactionRepo;
    AccountService &m_accountService;
    TransactionService &m_transactionService;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_TRANSFERSERVICE_H
