/**
 * @file StatisticsService.cpp
 * @brief Implémentation des calculs statistiques sur les transactions (B2, B6).
 * @author Groupe 08
 */

#include "services/StatisticsService.h"

#include "db/TransactionRepository.h"

StatisticsService::StatisticsService(TransactionRepository &transactionRepo, QObject *parent)
    : QObject(parent)
    , m_transactionRepo(transactionRepo)
{
}

QList<CategoryTotal> StatisticsService::expensesByCategory(const QDate &from, const QDate &to) const
{
    return m_transactionRepo.totalsByCategory(TransactionKind::Expense, from, to);
}

QList<CategoryTotal> StatisticsService::incomeByCategory(const QDate &from, const QDate &to) const
{
    return m_transactionRepo.totalsByCategory(TransactionKind::Income, from, to);
}

QList<BalancePoint> StatisticsService::balanceHistory(int accountId,
                                                      const QDate &from,
                                                      const QDate &to) const
{
    return m_transactionRepo.balanceHistory(accountId, from, to);
}

MonthlySummary StatisticsService::monthlySummary(const QDate &month) const
{
    MonthlySummary summary;
    const QDate ref = month.isValid() ? month : QDate::currentDate();
    const QDate start(ref.year(), ref.month(), 1);
    const QDate end(ref.year(), ref.month(), start.daysInMonth());
    summary.month = start;

    const QList<CategoryTotal> incomes = incomeByCategory(start, end);
    for (const CategoryTotal &item : incomes) {
        summary.income += item.total;
    }

    summary.topExpenses = expensesByCategory(start, end);
    for (const CategoryTotal &item : summary.topExpenses) {
        summary.expenses += item.total;
    }

    summary.net = summary.income - summary.expenses;
    return summary;
}
