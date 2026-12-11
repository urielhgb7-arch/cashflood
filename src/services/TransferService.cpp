/**
 * @file TransferService.cpp
 * @brief Implémentation des virements atomiques entre comptes et de l'exécution automatique planifiée.
 * @author Groupe 08
 */

#include "services/TransferService.h"

#include "db/AccountRepository.h"
#include "db/DatabaseManager.h"
#include "db/TransactionRepository.h"
#include "db/TransferRepository.h"
#include "models/Account.h"
#include "models/Transaction.h"
#include "services/AccountService.h"
#include "services/RecurrenceService.h"
#include "services/TransactionService.h"
#include "utils/AppInfo.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

TransferService::TransferService(DatabaseManager &dbManager,
                                 TransferRepository &transferRepo,
                                 AccountRepository &accountRepo,
                                 TransactionRepository &transactionRepo,
                                 AccountService &accountService,
                                 TransactionService &transactionService,
                                 QObject *parent)
    : QObject(parent)
    , m_dbManager(dbManager)
    , m_transferRepo(transferRepo)
    , m_accountRepo(accountRepo)
    , m_transactionRepo(transactionRepo)
    , m_accountService(accountService)
    , m_transactionService(transactionService)
{
}

bool TransferService::executeTransfer(int fromAccountId,
                                      int toAccountId,
                                      qint64 amount,
                                      const QDate &date,
                                      const QString &description)
{
    m_lastError.clear();
    if (fromAccountId <= 0 || toAccountId <= 0 || fromAccountId == toAccountId) {
        m_lastError = QStringLiteral("Choisissez deux comptes distincts pour effectuer un transfert.");
        return false;
    }
    if (amount <= 0) {
        m_lastError = QStringLiteral("Le montant du transfert doit être strictement positif.");
        return false;
    }
    if (!date.isValid()) {
        m_lastError = QStringLiteral("La date du transfert est invalide.");
        return false;
    }

    Account srcAcc;
    Account dstAcc;
    if (!m_accountRepo.findById(fromAccountId, srcAcc)) {
        m_lastError = QStringLiteral("Compte source introuvable.");
        return false;
    }
    if (!m_accountRepo.findById(toAccountId, dstAcc)) {
        m_lastError = QStringLiteral("Compte destination introuvable.");
        return false;
    }

    qint64 available = 0;
    if (!m_accountService.canAfford(fromAccountId, amount, 0, &available)) {
        m_lastError = QStringLiteral("Solde insuffisant sur '%1' (%2 disponibles pour %3 demandés).")
                          .arg(srcAcc.name,
                               AppInfo::formatAmount(available, srcAcc.currency),
                               AppInfo::formatAmount(amount, srcAcc.currency));
        return false;
    }

    const QString cleanNote = description.trimmed();
    const QString outDesc = cleanNote.isEmpty()
                                ? QStringLiteral("Virement -> %1").arg(dstAcc.name)
                                : QStringLiteral("Virement -> %1 : %2").arg(dstAcc.name, cleanNote);
    const QString inDesc = cleanNote.isEmpty()
                               ? QStringLiteral("Virement <- %1").arg(srcAcc.name)
                               : QStringLiteral("Virement <- %1 : %2").arg(srcAcc.name, cleanNote);

    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction SQL du virement.");
        return false;
    }

    QSqlQuery q(db);
    q.prepare(QStringLiteral(
        "INSERT INTO transactions "
        "(account_id, category_id, kind, amount, date, description, recurring_id, is_transfer) "
        "VALUES (:account_id, 1, :kind, :amount, :date, :description, NULL, 1)"));

    // 1) Sortie sur compte source
    q.bindValue(QStringLiteral(":account_id"), fromAccountId);
    q.bindValue(QStringLiteral(":kind"), QStringLiteral("expense"));
    q.bindValue(QStringLiteral(":amount"), amount);
    q.bindValue(QStringLiteral(":date"), date.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":description"), outDesc);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        db.rollback();
        return false;
    }

    // 2) Entrée sur compte destination
    q.bindValue(QStringLiteral(":account_id"), toAccountId);
    q.bindValue(QStringLiteral(":kind"), QStringLiteral("income"));
    q.bindValue(QStringLiteral(":amount"), amount);
    q.bindValue(QStringLiteral(":date"), date.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":description"), inDesc);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_lastError = db.lastError().text();
        db.rollback();
        return false;
    }

    m_transactionService.notifyExternalChange();
    emit transfersChanged();
    return true;
}

bool TransferService::createAutoTransfer(RecurringTransfer &transfer)
{
    m_lastError.clear();
    if (!validateAutoTransfer(transfer)) {
        return false;
    }
    if (!m_transferRepo.insert(transfer)) {
        m_lastError = m_transferRepo.lastError();
        return false;
    }
    emit transfersChanged();
    return true;
}

bool TransferService::updateAutoTransfer(const RecurringTransfer &transfer)
{
    m_lastError.clear();
    if (transfer.id <= 0 || !validateAutoTransfer(transfer)) {
        if (m_lastError.isEmpty()) {
            m_lastError = QStringLiteral("Transfert automatique invalide.");
        }
        return false;
    }
    if (!m_transferRepo.update(transfer)) {
        m_lastError = m_transferRepo.lastError();
        return false;
    }
    emit transfersChanged();
    return true;
}

bool TransferService::removeAutoTransfer(int id)
{
    m_lastError.clear();
    if (!m_transferRepo.remove(id)) {
        m_lastError = m_transferRepo.lastError();
        return false;
    }
    emit transfersChanged();
    return true;
}

QList<RecurringTransfer> TransferService::findAllAutoTransfers() const
{
    return m_transferRepo.findAll();
}

int TransferService::generateDue(const QDate &today)
{
    m_lastError.clear();
    if (!today.isValid()) {
        return 0;
    }

    int executedCount = 0;
    const QList<RecurringTransfer> dueList = m_transferRepo.findDue(today);

    for (RecurringTransfer rule : dueList) {
        if (!rule.active || !rule.nextDue.isValid()) {
            continue;
        }
        QDate occ = rule.nextDue;
        int guard = 0;
        while (rule.active && occ.isValid() && occ <= today && guard < 365) {
            ++guard;
            if (rule.endDate.isValid() && occ > rule.endDate) {
                rule.active = false;
                break;
            }
            const QString desc = rule.description.trimmed().isEmpty()
                                     ? QStringLiteral("Transfert automatique")
                                     : QStringLiteral("%1 (Auto)").arg(rule.description.trimmed());
            if (!executeTransfer(rule.fromAccountId, rule.toAccountId, rule.amount, occ, desc)) {
                // Stoppe la génération de cette règle sur solde insuffisant sans rendre le solde négatif
                break;
            }
            ++executedCount;
            occ = RecurrenceService::nextOccurrence(occ, rule.frequency);
            if (rule.endDate.isValid() && occ > rule.endDate) {
                rule.active = false;
            }
        }
        rule.nextDue = occ;
        m_transferRepo.update(rule);
    }

    if (executedCount > 0) {
        emit autoTransfersGenerated(executedCount);
        emit transfersChanged();
    }
    return executedCount;
}

QString TransferService::lastError() const
{
    return m_lastError;
}

bool TransferService::validateAutoTransfer(const RecurringTransfer &transfer) const
{
    if (transfer.fromAccountId <= 0 || transfer.toAccountId <= 0 || transfer.fromAccountId == transfer.toAccountId) {
        m_lastError = QStringLiteral("Choisissez deux comptes distincts pour le transfert automatique.");
        return false;
    }
    if (transfer.amount <= 0) {
        m_lastError = QStringLiteral("Le montant du transfert automatique doit être strictement positif.");
        return false;
    }
    if (!transfer.nextDue.isValid()) {
        m_lastError = QStringLiteral("La date de prochaine exécution est invalide.");
        return false;
    }
    Account dummy;
    if (!m_accountRepo.findById(transfer.fromAccountId, dummy)
        || !m_accountRepo.findById(transfer.toAccountId, dummy)) {
        m_lastError = QStringLiteral("Compte source ou destination introuvable.");
        return false;
    }
    return true;
}
