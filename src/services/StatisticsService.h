/**
 * @file StatisticsService.h
 * @brief Agrégations statistiques et synthèses mensuelles pour graphiques et rapports (B2, B6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_STATISTICSSERVICE_H
#define CASHFLOOD_SERVICES_STATISTICSSERVICE_H

#include "models/BalancePoint.h"
#include "models/CategoryTotal.h"
#include "models/MonthlySummary.h"

#include <QDate>
#include <QList>
#include <QObject>

class TransactionRepository;

/**
 * @brief Expose des vues agrégées (dépenses/revenus par catégorie, courbe de solde, résumé mensuel).
 */
class StatisticsService : public QObject
{
    Q_OBJECT

public:
    explicit StatisticsService(TransactionRepository &transactionRepo, QObject *parent = nullptr);

    QList<CategoryTotal> expensesByCategory(const QDate &from, const QDate &to) const;
    QList<CategoryTotal> incomeByCategory(const QDate &from, const QDate &to) const;
    QList<BalancePoint> balanceHistory(int accountId, const QDate &from, const QDate &to) const;
    MonthlySummary monthlySummary(const QDate &month) const;

private:
    TransactionRepository &m_transactionRepo;
};

#endif // CASHFLOOD_SERVICES_STATISTICSSERVICE_H
