/**
 * @file RecurrenceService.h
 * @brief Logique métier des transactions récurrentes et génération automatique des échéances (B5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_RECURRENCESERVICE_H
#define CASHFLOOD_SERVICES_RECURRENCESERVICE_H

#include "models/RecurringTransaction.h"

#include <QDate>
#include <QList>
#include <QObject>
#include <QString>

class RecurringTransactionRepository;
class TransactionService;

/**
 * @brief Gère les modèles de transactions récurrentes et rattrape toutes les échéances dues.
 */
class RecurrenceService : public QObject
{
    Q_OBJECT

public:
    RecurrenceService(RecurringTransactionRepository &recurringRepo,
                      TransactionService &transactionService,
                      QObject *parent = nullptr);

    bool create(RecurringTransaction &recurring);
    bool update(const RecurringTransaction &recurring);
    bool remove(int id);
    QList<RecurringTransaction> findAll() const;

    /**
     * @brief Génère toutes les occurrences manquées jusqu'à today inclus, avance nextDue
     *        et désactive les règles dont endDate est dépassée.
     * @return Nombre de transactions effectivement créées.
     */
    int generateDue(const QDate &today = QDate::currentDate());

    /**
     * @brief Calcule l'échéance suivante en gérant correctement les fins de mois (ex. 31 janv -> 28/29 fév).
     */
    static QDate nextOccurrence(const QDate &date, RecurrenceFrequency frequency);

    QString lastError() const;

signals:
    void recurringChanged();
    void transactionsGenerated(int count);

private:
    bool validate(const RecurringTransaction &recurring) const;

    RecurringTransactionRepository &m_recurringRepo;
    TransactionService &m_transactionService;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_RECURRENCESERVICE_H
