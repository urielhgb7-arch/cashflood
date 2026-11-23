/**
 * @file BudgetBarChart.h
 * @brief Graphique en barres comparant budget prévu et montant dépensé (Qt Charts) (B2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_BUDGETBARCHART_H
#define CASHFLOOD_VIEWS_BUDGETBARCHART_H

#include "models/BudgetStatus.h"

#include <QList>
#include <QWidget>

namespace QtCharts {
class QChart;
class QChartView;
} // namespace QtCharts

class BudgetBarChart : public QWidget
{
    Q_OBJECT

public:
    explicit BudgetBarChart(QWidget *parent = nullptr);

    void setData(const QList<BudgetStatus> &statuses);

private:
    QtCharts::QChart *m_chart = nullptr;
    QtCharts::QChartView *m_chartView = nullptr;
};

#endif // CASHFLOOD_VIEWS_BUDGETBARCHART_H
