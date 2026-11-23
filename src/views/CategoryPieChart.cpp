/**
 * @file CategoryPieChart.cpp
 * @brief Implémentation du camembert par catégorie (Qt Charts) (B2).
 * @author Groupe 08
 */

#include "views/CategoryPieChart.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QColor>
#include <QPainter>
#include <QVBoxLayout>

CategoryPieChart::CategoryPieChart(QWidget *parent)
    : QWidget(parent)
{
    m_chart = new QtCharts::QChart();
    m_chart->legend()->setAlignment(Qt::AlignRight);
    m_chart->setAnimationOptions(QtCharts::QChart::SeriesAnimations);

    m_chartView = new QtCharts::QChartView(m_chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing, true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_chartView);
}

void CategoryPieChart::setData(const QList<CategoryTotal> &totals, const QString &title)
{
    m_chart->removeAllSeries();
    m_chart->setTitle(title);

    auto *series = new QtCharts::QPieSeries(m_chart);
    for (const CategoryTotal &item : totals) {
        if (item.total <= 0) {
            continue;
        }
        QtCharts::QPieSlice *slice = series->append(item.categoryName, static_cast<qreal>(item.total));
        const QColor c(item.color);
        if (c.isValid()) {
            slice->setColor(c);
        }
    }

    if (series->count() == 0) {
        auto *emptySlice = series->append(QStringLiteral("Aucune donnée"), 1.0);
        emptySlice->setColor(QColor(QStringLiteral("#CBD5E1")));
    }

    m_chart->addSeries(series);
}
