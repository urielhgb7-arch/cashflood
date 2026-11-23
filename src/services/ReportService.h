/**
 * @file ReportService.h
 * @brief Génération de rapports financiers mensuels au format PDF via QPdfWriter (B6).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_REPORTSERVICE_H
#define CASHFLOOD_SERVICES_REPORTSERVICE_H

#include <QDate>
#include <QObject>
#include <QString>

class BudgetService;
class StatisticsService;

/**
 * @brief Construit un document HTML structuré puis l'exporte en PDF sans dépendance externe.
 */
class ReportService : public QObject
{
    Q_OBJECT

public:
    ReportService(StatisticsService &statisticsService,
                  BudgetService &budgetService,
                  QObject *parent = nullptr);

    bool exportMonthlyPdf(const QDate &month, const QString &path) const;
    QString lastError() const;

private:
    StatisticsService &m_statisticsService;
    BudgetService &m_budgetService;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_REPORTSERVICE_H
