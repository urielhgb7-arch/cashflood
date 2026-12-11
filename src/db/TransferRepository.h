/**
 * @file TransferRepository.h
 * @brief Dépôt SQLite des virements automatiques planifiés entre comptes (table recurring_transfers).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_TRANSFERREPOSITORY_H
#define CASHFLOOD_DB_TRANSFERREPOSITORY_H

#include "models/RecurringTransfer.h"

#include <QList>
#include <QString>

class DatabaseManager;

/**
 * @brief Encapsule toutes les requêtes SQL préparées sur recurring_transfers.
 */
class TransferRepository
{
public:
    /** @brief Construit le dépôt lié au gestionnaire de base de données. */
    explicit TransferRepository(DatabaseManager &dbManager);

    /** @brief Insère un virement automatique et renseigne son id généré. */
    bool insert(RecurringTransfer &transfer);
    /** @brief Met à jour un virement automatique existant. */
    bool update(const RecurringTransfer &transfer);
    /** @brief Supprime un virement automatique par identifiant. */
    bool remove(int id);
    /** @brief Retourne tous les virements automatiques triés par prochaine échéance. */
    QList<RecurringTransfer> findAll() const;
    /** @brief Retourne les virements automatiques actifs dont next_due <= onOrBefore. */
    QList<RecurringTransfer> findDue(const QDate &onOrBefore) const;
    /** @brief Retourne le dernier message d'erreur SQLite rencontré. */
    QString lastError() const;

private:
    DatabaseManager &m_dbManager;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_DB_TRANSFERREPOSITORY_H
