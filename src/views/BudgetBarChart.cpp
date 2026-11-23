/**
 * @file BudgetBarChart.cpp
 * @brief Implémentation du graphique en barres Budget vs Dépensé (B2).
 * @author Groupe 08
 */

#include "views/BudgetBarChart.h"

#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>
#include <QColor>
#include <QPainter>
#include <QVBoxLayout>

BudgetBarChart::BudgetBarChart(QWidget *parent)
    : QWidget(parent)
{
    m_chart = new QtCharts::QChart();
    m_chart->setTitle(QStringLiteral("Budgets : Plafond vs Dépensé"));
    m_chart->setAnimationOptions(QtCharts::QChart::SeriesAnimations);

    m_chartView = new QtCharts::QChartView(m_chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing, true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_chartView);
}

void BudgetBarChart::setData(const QList<BudgetStatus> &statuses)
{
    m_chart->removeAllSeries();
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        m_chart->removeAxis(axis);
    }

    if (statuses.isEmpty()) {
        return;
    }

    auto *limitSet = new QtCharts::QBarSet(QStringLiteral("Plafond"));
    limitSet->setColor(QColor(QStringLiteral("#38BDF8")));
    auto *spentSet = new QtCharts::QBarSet(QStringLiteral("Dépensé"));
    spentSet->setColor(QColor(QStringLiteral("#F97316")));

    QStringList names;
    qint64 maxVal = 0;

    for (const BudgetStatus &st : statuses) {
        names.append(st.budget.name);
        *limitSet << static_cast<qreal>(st.budget.limitAmount);
        *spentSet << static_cast<qreal>(st.spent);
        if (st.budget.limitAmount > maxVal) {
            maxVal = st.budget.limitAmount;
        }
        if (st.spent > maxVal) {
            maxVal = st.spent;
        }
    }

    auto *series = new QtCharts::QBarSeries(m_chart);
    series->append(limitSet);
    series->append(spentSet);

    auto *axisX = new QtCharts::QBarCategoryAxis(m_chart);
    axisX->append(names);
    auto *axisY = new QtCharts::QValueAxis(m_chart);
    axisY->setRange(0, static_cast<qreal>(maxVal > 0 ? (maxVal * 11 / 10) : 1000));
    axisY->setLabelFormat(QStringLiteral("%.0f"));

    m_chart->addSeries(series);
    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
}
