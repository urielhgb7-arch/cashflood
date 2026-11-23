/**
 * @file CategoryPieChart.h
 * @brief Graphique camembert de répartition des montants par catégorie via Qt Charts (B2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_CATEGORYPIECHART_H
#define CASHFLOOD_VIEWS_CATEGORYPIECHART_H

#include "models/CategoryTotal.h"

#include <QList>
#include <QString>
#include <QWidget>

namespace QtCharts {
class QChart;
class QChartView;
} // namespace QtCharts

class CategoryPieChart : public QWidget
{
    Q_OBJECT

public:
    explicit CategoryPieChart(QWidget *parent = nullptr);

    void setData(const QList<CategoryTotal> &totals,
                 const QString &title = QStringLiteral("Répartition par catégorie"));

private:
    QtCharts::QChart *m_chart = nullptr;
    QtCharts::QChartView *m_chartView = nullptr;
};

#endif // CASHFLOOD_VIEWS_CATEGORYPIECHART_H
