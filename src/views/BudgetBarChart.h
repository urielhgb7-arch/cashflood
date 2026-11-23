/**
 * @file BudgetBarChart.h
 * @brief Graphique en barres comparant budget prévu et montant dépensé adaptatif clair/sombre (B2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_BUDGETBARCHART_H
#define CASHFLOOD_VIEWS_BUDGETBARCHART_H

#include "models/BudgetStatus.h"
#include "models/Enums.h"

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
    void applyTheme(ThemeMode mode);

private:
    QtCharts::QChart *m_chart = nullptr;
    QtCharts::QChartView *m_chartView = nullptr;
    ThemeMode m_themeMode = ThemeMode::Light;
};

#endif // CASHFLOOD_VIEWS_BUDGETBARCHART_H
