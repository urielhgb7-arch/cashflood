/**
 * @file StatisticsService.cpp
 * @brief Implémentation des statistiques mensuelles, heatmap quotidienne, Safe-to-Spend et score santé.
 * @author Groupe 08
 */

#include "services/StatisticsService.h"

#include "db/TransactionRepository.h"
#include "models/TransactionFilter.h"

StatisticsService::StatisticsService(TransactionRepository &transactionRepo, QObject *parent)
    : QObject(parent)
    , m_transactionRepo(transactionRepo)
{
}

QList<CategoryTotal> StatisticsService::expensesByCategory(const QDate &from, const QDate &to, int accountId) const
{
    return m_transactionRepo.totalsByCategory(TransactionKind::Expense, from, to, accountId);
}

QList<CategoryTotal> StatisticsService::incomeByCategory(const QDate &from, const QDate &to, int accountId) const
{
    return m_transactionRepo.totalsByCategory(TransactionKind::Income, from, to, accountId);
}

QList<BalancePoint> StatisticsService::balanceHistory(int accountId,
                                                      const QDate &from,
                                                      const QDate &to) const
{
    return m_transactionRepo.balanceHistory(accountId, from, to);
}

MonthlySummary StatisticsService::monthlySummary(const QDate &month) const
{
    const QDate ref = month.isValid() ? month : QDate::currentDate();
    const QDate start(ref.year(), ref.month(), 1);
    const QDate end(ref.year(), ref.month(), start.daysInMonth());
    return periodSummary(start, end, 0);
}

MonthlySummary StatisticsService::periodSummary(const QDate &from, const QDate &to, int accountId) const
{
    MonthlySummary summary;
    const QDate start = from.isValid() ? from : QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    const QDate end = (to.isValid() && to >= start) ? to : start;
    summary.month = start;

    const QList<CategoryTotal> incomes = incomeByCategory(start, end, accountId);
    for (const CategoryTotal &item : incomes) {
        summary.income += item.total;
    }

    summary.topExpenses = expensesByCategory(start, end, accountId);
    for (const CategoryTotal &item : summary.topExpenses) {
        summary.expenses += item.total;
    }

    summary.net = summary.income - summary.expenses;
    return summary;
}

QMap<QDate, qint64> StatisticsService::dailyExpenses(const QDate &from, const QDate &to) const
{
    QMap<QDate, qint64> map;
    if (!from.isValid() || !to.isValid() || from > to) {
        return map;
    }

    TransactionFilter filter;
    filter.kind = static_cast<int>(TransactionKind::Expense);
    filter.transferFilter = 0;
    filter.from = from;
    filter.to = to;

    const QList<Transaction> list = m_transactionRepo.find(filter);
    for (const Transaction &tx : list) {
        if (tx.date.isValid() && tx.amount > 0) {
            map[tx.date] += tx.amount;
        }
    }
    return map;
}

QMap<QDate, DailyCashFlow> StatisticsService::dailyCashFlow(const QDate &from, const QDate &to) const
{
    QMap<QDate, DailyCashFlow> map;
    if (!from.isValid() || !to.isValid() || from > to) {
        return map;
    }

    TransactionFilter filter;
    filter.transferFilter = 0;
    filter.from = from;
    filter.to = to;

    const QList<Transaction> list = m_transactionRepo.find(filter);
    for (const Transaction &tx : list) {
        if (!tx.date.isValid() || tx.amount <= 0) {
            continue;
        }
        if (tx.kind == TransactionKind::Income) {
            map[tx.date].income += tx.amount;
        } else {
            map[tx.date].expenses += tx.amount;
        }
    }
    return map;
}

qint64 StatisticsService::safeToSpendDaily(qint64 totalLiquidBalance,
                                           qint64 upcomingFixedCosts,
                                           const QDate &refDate) const
{
    const QDate ref = refDate.isValid() ? refDate : QDate::currentDate();
    const int daysRemaining = qMax(1, ref.daysInMonth() - ref.day() + 1);
    const qint64 available = qMax<qint64>(0, totalLiquidBalance - qMax<qint64>(0, upcomingFixedCosts));
    return available / daysRemaining;
}

int StatisticsService::financialHealthScore(const QDate &refDate,
                                            qint64 totalAssets,
                             qint64 totalDebt,
                                            int budgetAlertsCount) const
{
    const MonthlySummary ms = monthlySummary(refDate);
    int score = 50;

    if (ms.income > 0) {
        const double savingsRate = static_cast<double>(ms.net) / static_cast<double>(ms.income);
        score += qBound(-25, static_cast<int>(qRound(savingsRate * 60.0)), 25);
    } else if (ms.expenses == 0) {
        score += 5;
    }

    if (totalAssets > 0) {
        const double debtRatio = static_cast<double>(qMax<qint64>(0, totalDebt))
                                 / static_cast<double>(totalAssets);
        if (debtRatio <= 0.15) {
            score += 15;
        } else if (debtRatio <= 0.45) {
            score += 5;
        } else {
            score -= 15;
        }
    } else if (totalDebt > 0) {
        score -= 15;
    }

    score += (budgetAlertsCount == 0) ? 10 : -qMin(20, budgetAlertsCount * 6);
    return qBound(0, score, 100);
}
