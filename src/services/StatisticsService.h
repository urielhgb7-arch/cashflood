/**
 * @file StatisticsService.h
 * @brief Agrégations statistiques, heatmap quotidienne, Reste à vivre et Score Santé (B2, B6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_STATISTICSSERVICE_H
#define CASHFLOOD_SERVICES_STATISTICSSERVICE_H

#include "models/BalancePoint.h"
#include "models/CategoryTotal.h"
#include "models/MonthlySummary.h"

#include <QDate>
#include <QList>
#include <QMap>
#include <QObject>

class TransactionRepository;

/**
 * @brief Expose des vues agrégées, la série quotidienne pour la heatmap GitHub,
 *        le Reste à vivre (Safe-to-Spend) et un score de santé financière (0-100).
 */
class StatisticsService : public QObject
{
    Q_OBJECT

public:
    explicit StatisticsService(TransactionRepository &transactionRepo, QObject *parent = nullptr);

    QList<CategoryTotal> expensesByCategory(const QDate &from, const QDate &to, int accountId = 0) const;
    QList<CategoryTotal> incomeByCategory(const QDate &from, const QDate &to, int accountId = 0) const;
    QList<BalancePoint> balanceHistory(int accountId, const QDate &from, const QDate &to) const;
    MonthlySummary monthlySummary(const QDate &month) const;

    /**
     * @brief Agrège revenus, dépenses, solde net et top catégories sur [from, to] pour un compte ou tous (0).
     */
    MonthlySummary periodSummary(const QDate &from, const QDate &to, int accountId = 0) const;

    /**
     * @brief Agrège le total des dépenses jour par jour sur [from, to] inclus.
     */
    QMap<QDate, qint64> dailyExpenses(const QDate &from, const QDate &to) const;

    /**
     * @brief Agrège les gains et dépenses jour par jour sur [from, to] inclus.
     */
    QMap<QDate, DailyCashFlow> dailyCashFlow(const QDate &from, const QDate &to) const;

    /**
     * @brief Calcule le reste à vivre quotidien sécurisé jusqu'à la fin du mois.
     */
    qint64 safeToSpendDaily(qint64 totalLiquidBalance,
                            qint64 upcomingFixedCosts,
                            const QDate &refDate = QDate::currentDate()) const;

    /**
     * @brief Calcule un score déterministe de santé financière sur 100.
     */
    int financialHealthScore(const QDate &refDate,
                             qint64 totalAssets,
                             qint64 totalDebt,
                             int budgetAlertsCount) const;

private:
    TransactionRepository &m_transactionRepo;
};

#endif // CASHFLOOD_SERVICES_STATISTICSSERVICE_H
