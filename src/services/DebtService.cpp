/**
 * @file DebtService.cpp
 * @brief Implémentation de DebtService : validation CRUD, règlements et calcul des indicateurs.
 * @author Groupe 08
 */

#include "services/DebtService.h"

#include "db/DebtRepository.h"
#include "models/Transaction.h"
#include "services/TransactionService.h"

DebtService::DebtService(DebtRepository &debtRepo,
                         TransactionService *transactionService,
                         QObject *parent)
    : QObject(parent)
    , m_debtRepo(debtRepo)
    , m_transactionService(transactionService)
{
}

bool DebtService::add(Debt &debt)
{
    return addWithInitialMovement(debt, DebtInitialImpact::None, 0, 1);
}

bool DebtService::addWithInitialMovement(Debt &debt,
                                         DebtInitialImpact impact,
                                         int accountId,
                                         int categoryId)
{
    m_lastError.clear();
    if (!debt.createdDate.isValid()) {
        debt.createdDate = QDate::currentDate();
    }
    if (!validate(debt)) {
        return false;
    }

    if (impact != DebtInitialImpact::None) {
        if (accountId <= 0 || m_transactionService == nullptr) {
            m_lastError = QStringLiteral("Veuillez sélectionner un compte valide pour imputer ce prêt.");
            return false;
        }
        Transaction tx;
        tx.accountId = accountId;
        tx.categoryId = (categoryId > 0) ? categoryId : 1;
        tx.kind = (impact == DebtInitialImpact::CreditAccount)
                      ? TransactionKind::Income
                      : TransactionKind::Expense;
        tx.amount = debt.totalAmount;
        tx.date = debt.createdDate;
        tx.description = (impact == DebtInitialImpact::CreditAccount)
                             ? QStringLiteral("Prêt reçu : %1").arg(debt.title)
                             : QStringLiteral("Prêt accordé / Dépense : %1").arg(debt.title);
        if (!m_transactionService->add(tx)) {
            m_lastError = m_transactionService->lastError();
            return false;
        }
    }

    if (!m_debtRepo.insert(debt)) {
        m_lastError = m_debtRepo.lastError();
        return false;
    }
    emit debtsChanged();
    if (debt.isSettled()) {
        emit debtSettled(debt.id, debt.title, debt.kind);
    }
    return true;
}

bool DebtService::update(const Debt &debt)
{
    m_lastError.clear();
    if (debt.id <= 0) {
        m_lastError = QStringLiteral("Identifiant de dette invalide.");
        return false;
    }
    if (!validate(debt)) {
        return false;
    }

    Debt previous;
    const bool hadPrev = m_debtRepo.findById(debt.id, previous);

    if (!m_debtRepo.update(debt)) {
        m_lastError = m_debtRepo.lastError();
        return false;
    }
    emit debtsChanged();
    if ((!hadPrev || !previous.isSettled()) && debt.isSettled()) {
        emit debtSettled(debt.id, debt.title, debt.kind);
    }
    return true;
}

bool DebtService::remove(int id)
{
    m_lastError.clear();
    if (!m_debtRepo.remove(id)) {
        m_lastError = m_debtRepo.lastError();
        return false;
    }
    emit debtsChanged();
    return true;
}

bool DebtService::findById(int id, Debt &out) const
{
    m_lastError.clear();
    if (!m_debtRepo.findById(id, out)) {
        m_lastError = m_debtRepo.lastError();
        return false;
    }
    return true;
}

QList<Debt> DebtService::findAll(int kindFilter, bool onlyUnsettled) const
{
    const QList<Debt> all = m_debtRepo.findAll();
    QList<Debt> out;
    for (const Debt &d : all) {
        if (kindFilter >= 0 && static_cast<int>(d.kind) != kindFilter) {
            continue;
        }
        if (onlyUnsettled && d.isSettled()) {
            continue;
        }
        out.append(d);
    }
    return out;
}

DebtSummary DebtService::summary(const QDate &today) const
{
    DebtSummary s;
    const QList<Debt> all = m_debtRepo.findAll();
    for (const Debt &d : all) {
        s.totalSettledAmount += qMin(d.paidAmount, d.totalAmount);
        const qint64 rem = d.remainingAmount();
        if (rem > 0) {
            if (d.kind == DebtKind::Payable) {
                s.totalPayableRemaining += rem;
                ++s.activePayableCount;
            } else {
                s.totalReceivableRemaining += rem;
                ++s.activeReceivableCount;
            }
            if (d.isOverdue(today)) {
                ++s.overdueCount;
            }
        }
    }
    return s;
}

bool DebtService::recordPayment(int debtId,
                                qint64 paymentAmount,
                                int accountId,
                                int categoryId,
                                const QDate &date)
{
    m_lastError.clear();
    if (paymentAmount <= 0) {
        m_lastError = QStringLiteral("Le montant du règlement doit être strictement positif.");
        return false;
    }

    Debt d;
    if (!m_debtRepo.findById(debtId, d)) {
        m_lastError = m_debtRepo.lastError();
        return false;
    }

    const qint64 rem = d.remainingAmount();
    if (rem <= 0) {
        m_lastError = QStringLiteral("Cette dette est déjà entièrement soldée.");
        return false;
    }
    if (paymentAmount > rem) {
        m_lastError = QStringLiteral("Le règlement dépasse le solde restant.");
        return false;
    }

    if (accountId > 0 && m_transactionService != nullptr) {
        Transaction tx;
        tx.accountId = accountId;
        tx.categoryId = (categoryId > 0) ? categoryId : 1;
        tx.kind = (d.kind == DebtKind::Payable) ? TransactionKind::Expense : TransactionKind::Income;
        tx.amount = paymentAmount;
        tx.date = date.isValid() ? date : QDate::currentDate();
        tx.description = (d.kind == DebtKind::Payable)
                             ? QStringLiteral("Règlement dette : %1").arg(d.title)
                             : QStringLiteral("Encaissement créance : %1").arg(d.title);
        if (!m_transactionService->add(tx)) {
            m_lastError = m_transactionService->lastError();
            return false;
        }
    }

    d.paidAmount += paymentAmount;
    if (!m_debtRepo.update(d)) {
        m_lastError = m_debtRepo.lastError();
        return false;
    }

    emit debtsChanged();
    if (d.isSettled()) {
        emit debtSettled(d.id, d.title, d.kind);
    }
    return true;
}

QList<Debt> DebtService::dueSoonOrOverdue(const QDate &today, int withinDays) const
{
    QList<Debt> list;
    const QDate limitDate = today.addDays(withinDays);
    for (const Debt &d : m_debtRepo.findAll()) {
        if (!d.isSettled() && d.dueDate.isValid() && d.dueDate <= limitDate) {
            list.append(d);
        }
    }
    return list;
}

QString DebtService::lastError() const
{
    return m_lastError;
}

bool DebtService::validate(const Debt &debt) const
{
    if (debt.title.trimmed().isEmpty()) {
        m_lastError = QStringLiteral("Le libellé de la dette est obligatoire.");
        return false;
    }
    if (debt.totalAmount <= 0) {
        m_lastError = QStringLiteral("Le montant total doit être strictement positif.");
        return false;
    }
    if (debt.paidAmount < 0 || debt.paidAmount > debt.totalAmount) {
        m_lastError = QStringLiteral("Le montant déjà réglé doit être compris entre 0 et le total.");
        return false;
    }
    return true;
}
