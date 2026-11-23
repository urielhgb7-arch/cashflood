/**
 * @file RecurrenceService.cpp
 * @brief Implémentation de la génération automatique des transactions récurrentes (B5).
 * @author Groupe 08
 */

#include "services/RecurrenceService.h"

#include "db/RecurringTransactionRepository.h"
#include "services/TransactionService.h"

RecurrenceService::RecurrenceService(RecurringTransactionRepository &recurringRepo,
                                     TransactionService &transactionService,
                                     QObject *parent)
    : QObject(parent)
    , m_recurringRepo(recurringRepo)
    , m_transactionService(transactionService)
{
}

bool RecurrenceService::create(RecurringTransaction &recurring)
{
    m_lastError.clear();
    if (!validate(recurring)) {
        return false;
    }

    if (!m_recurringRepo.insert(recurring)) {
        m_lastError = m_recurringRepo.lastError();
        return false;
    }

    emit recurringChanged();
    return true;
}

bool RecurrenceService::update(const RecurringTransaction &recurring)
{
    m_lastError.clear();
    if (recurring.id <= 0) {
        m_lastError = QStringLiteral("Identifiant de récurrence invalide.");
        return false;
    }
    if (!validate(recurring)) {
        return false;
    }

    if (!m_recurringRepo.update(recurring)) {
        m_lastError = m_recurringRepo.lastError();
        return false;
    }

    emit recurringChanged();
    return true;
}

bool RecurrenceService::remove(int id)
{
    m_lastError.clear();
    if (!m_recurringRepo.remove(id)) {
        m_lastError = m_recurringRepo.lastError();
        return false;
    }

    emit recurringChanged();
    return true;
}

QList<RecurringTransaction> RecurrenceService::findAll() const
{
    return m_recurringRepo.findAll();
}

int RecurrenceService::generateDue(const QDate &today)
{
    m_lastError.clear();
    const QDate effectiveToday = today.isValid() ? today : QDate::currentDate();
    const QList<RecurringTransaction> dueList = m_recurringRepo.findDue(effectiveToday);

    int totalGenerated = 0;
    bool anyRuleUpdated = false;

    for (RecurringTransaction rec : dueList) {
        // Rattrapage complet de toutes les échéances manquées jusqu'à today inclus
        while (rec.active
               && rec.nextDue.isValid()
               && rec.nextDue <= effectiveToday
               && (!rec.endDate.isValid() || rec.nextDue <= rec.endDate)) {
            Transaction tx;
            tx.accountId = rec.accountId;
            tx.categoryId = rec.categoryId;
            tx.kind = rec.kind;
            tx.amount = rec.amount;
            tx.date = rec.nextDue;
            tx.description = rec.description;
            tx.recurringId = rec.id;

            if (!m_transactionService.add(tx)) {
                m_lastError = m_transactionService.lastError();
                break;
            }

            ++totalGenerated;
            rec.nextDue = nextOccurrence(rec.nextDue, rec.frequency);
            if (rec.endDate.isValid() && rec.nextDue > rec.endDate) {
                rec.active = false;
            }
            anyRuleUpdated = true;
        }

        if (!m_recurringRepo.update(rec)) {
            m_lastError = m_recurringRepo.lastError();
        }
    }

    if (anyRuleUpdated) {
        emit recurringChanged();
    }
    if (totalGenerated > 0) {
        emit transactionsGenerated(totalGenerated);
    }

    return totalGenerated;
}

QDate RecurrenceService::nextOccurrence(const QDate &date, RecurrenceFrequency frequency)
{
    if (!date.isValid()) {
        return QDate();
    }

    // QDate::addMonths / addYears gèrent nativement les fins de mois (31 janv -> 28/29 fév)
    switch (frequency) {
    case RecurrenceFrequency::Daily:
        return date.addDays(1);
    case RecurrenceFrequency::Weekly:
        return date.addDays(7);
    case RecurrenceFrequency::Monthly:
        return date.addMonths(1);
    case RecurrenceFrequency::Yearly:
        return date.addYears(1);
    }
    return date.addMonths(1);
}

QString RecurrenceService::lastError() const
{
    return m_lastError;
}

bool RecurrenceService::validate(const RecurringTransaction &recurring) const
{
    if (recurring.accountId <= 0) {
        m_lastError = QStringLiteral("Veuillez sélectionner un compte pour cette récurrence.");
        return false;
    }
    if (recurring.categoryId <= 0) {
        m_lastError = QStringLiteral("Veuillez sélectionner une catégorie pour cette récurrence.");
        return false;
    }
    if (recurring.amount < 0) {
        m_lastError = QStringLiteral("Le montant d'une récurrence doit être positif ou nul.");
        return false;
    }
    if (!recurring.nextDue.isValid()) {
        m_lastError = QStringLiteral("La date de prochaine échéance est invalide.");
        return false;
    }
    if (recurring.endDate.isValid() && recurring.endDate < recurring.nextDue) {
        m_lastError = QStringLiteral("La date de fin ne peut pas précéder la prochaine échéance.");
        return false;
    }
    return true;
}
