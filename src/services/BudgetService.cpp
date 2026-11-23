/**
 * @file BudgetService.cpp
 * @brief Implémentation du calcul de périodes budgétaires et des alertes de dépassement (F4).
 * @author Groupe 08
 */

#include "services/BudgetService.h"

#include "db/BudgetRepository.h"
#include "db/TransactionRepository.h"

namespace {

/**
 * @brief Calcule l'intervalle [start, end] inclus de la période budgétaire contenant refDate,
 *        ancré sur budgetStartDate.
 */
void computePeriodWindow(const QDate &budgetStartDate,
                         BudgetPeriod period,
                         const QDate &refDate,
                         QDate &outStart,
                         QDate &outEnd)
{
    const QDate effectiveRef = refDate.isValid() ? refDate : QDate::currentDate();
    QDate anchor = budgetStartDate.isValid() ? budgetStartDate : QDate(effectiveRef.year(), effectiveRef.month(), 1);

    auto stepForward = [period](const QDate &d) -> QDate {
        switch (period) {
        case BudgetPeriod::Weekly:
            return d.addDays(7);
        case BudgetPeriod::Monthly:
            return d.addMonths(1);
        case BudgetPeriod::Yearly:
            return d.addYears(1);
        }
        return d.addMonths(1);
    };

    auto stepBackward = [period](const QDate &d) -> QDate {
        switch (period) {
        case BudgetPeriod::Weekly:
            return d.addDays(-7);
        case BudgetPeriod::Monthly:
            return d.addMonths(-1);
        case BudgetPeriod::Yearly:
            return d.addYears(-1);
        }
        return d.addMonths(-1);
    };

    // Aligne la fenêtre vers l'avant ou l'arrière jusqu'à encadrer effectiveRef
    while (stepForward(anchor) <= effectiveRef) {
        anchor = stepForward(anchor);
    }
    while (anchor > effectiveRef) {
        anchor = stepBackward(anchor);
    }

    outStart = anchor;
    outEnd = stepForward(anchor).addDays(-1);
}

} // namespace

BudgetService::BudgetService(BudgetRepository &budgetRepo,
                             TransactionRepository &transactionRepo,
                             QObject *parent)
    : QObject(parent)
    , m_budgetRepo(budgetRepo)
    , m_transactionRepo(transactionRepo)
{
}

bool BudgetService::create(Budget &budget)
{
    m_lastError.clear();
    budget.name = budget.name.trimmed();
    if (budget.name.isEmpty()) {
        m_lastError = QStringLiteral("Le nom du budget ne peut pas être vide.");
        return false;
    }
    if (budget.limitAmount <= 0) {
        m_lastError = QStringLiteral("Le plafond du budget doit être strictement positif.");
        return false;
    }
    if (!budget.startDate.isValid()) {
        budget.startDate = QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    }
    if (budget.categoryIds.isEmpty()) {
        m_lastError = QStringLiteral("Sélectionnez au moins une catégorie pour ce budget.");
        return false;
    }

    if (!m_budgetRepo.insert(budget)) {
        m_lastError = m_budgetRepo.lastError();
        return false;
    }

    emit budgetsChanged();
    return true;
}

bool BudgetService::update(const Budget &budget)
{
    m_lastError.clear();
    if (budget.id <= 0) {
        m_lastError = QStringLiteral("Identifiant de budget invalide.");
        return false;
    }

    Budget sanitized = budget;
    sanitized.name = sanitized.name.trimmed();
    if (sanitized.name.isEmpty()) {
        m_lastError = QStringLiteral("Le nom du budget ne peut pas être vide.");
        return false;
    }
    if (sanitized.limitAmount <= 0) {
        m_lastError = QStringLiteral("Le plafond du budget doit être strictement positif.");
        return false;
    }
    if (sanitized.categoryIds.isEmpty()) {
        m_lastError = QStringLiteral("Sélectionnez au moins une catégorie pour ce budget.");
        return false;
    }

    if (!m_budgetRepo.update(sanitized)) {
        m_lastError = m_budgetRepo.lastError();
        return false;
    }

    emit budgetsChanged();
    return true;
}

bool BudgetService::remove(int id)
{
    m_lastError.clear();
    if (!m_budgetRepo.remove(id)) {
        m_lastError = m_budgetRepo.lastError();
        return false;
    }

    emit budgetsChanged();
    return true;
}

QList<Budget> BudgetService::findAll() const
{
    return m_budgetRepo.findAll();
}

BudgetStatus BudgetService::status(int budgetId, const QDate &refDate) const
{
    Budget budget;
    if (!m_budgetRepo.findById(budgetId, budget)) {
        m_lastError = m_budgetRepo.lastError();
        return BudgetStatus();
    }
    return computeStatus(budget, refDate);
}

QList<BudgetStatus> BudgetService::allStatuses(const QDate &refDate) const
{
    QList<BudgetStatus> result;
    const QList<Budget> budgets = m_budgetRepo.findAll();
    for (const Budget &budget : budgets) {
        result.append(computeStatus(budget, refDate));
    }
    return result;
}

void BudgetService::checkBudgetsForCategory(int categoryId, const QDate &txDate)
{
    const QList<Budget> budgets = m_budgetRepo.findAll();
    for (const Budget &budget : budgets) {
        if (!budget.active || !budget.categoryIds.contains(categoryId)) {
            continue;
        }
        const BudgetStatus st = computeStatus(budget, txDate);
        if (st.overLimit) {
            emit budgetExceeded(budget.id);
        }
    }
}

QString BudgetService::lastError() const
{
    return m_lastError;
}

BudgetStatus BudgetService::computeStatus(const Budget &budget, const QDate &refDate) const
{
    BudgetStatus st;
    st.budget = budget;
    computePeriodWindow(budget.startDate, budget.period, refDate, st.periodStart, st.periodEnd);
    st.spent = m_transactionRepo.totalExpenses(budget.categoryIds, st.periodStart, st.periodEnd);
    // Protection explicite contre toute division par zéro
    st.percentUsed = (budget.limitAmount > 0)
                         ? (static_cast<double>(st.spent) / static_cast<double>(budget.limitAmount))
                         : 0.0;
    st.overLimit = (budget.limitAmount > 0 && st.spent > budget.limitAmount);
    return st;
}
