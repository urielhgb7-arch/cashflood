/**
 * @file BalanceLineChart.cpp
 * @brief Implémentation de la courbe d'évolution du solde (Qt Charts) (B2).
 * @author Groupe 08
 */

#include "views/BalanceLineChart.h"

#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QDateTime>
#include <QPainter>
#include <QVBoxLayout>

BalanceLineChart::BalanceLineChart(QWidget *parent)
    : QWidget(parent)
{
    m_chart = new QtCharts::QChart();
    m_chart->legend()->hide();
    m_chart->setAnimationOptions(QtCharts::QChart::SeriesAnimations);

    m_chartView = new QtCharts::QChartView(m_chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing, true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_chartView);
}

void BalanceLineChart::setData(const QList<BalancePoint> &points, const QString &title)
{
    m_chart->removeAllSeries();
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        m_chart->removeAxis(axis);
    }
    m_chart->setTitle(title);

    if (points.isEmpty()) {
        return;
    }

    auto *series = new QtCharts::QLineSeries(m_chart);
    auto *axisX = new QtCharts::QCategoryAxis(m_chart);
    auto *axisY = new QtCharts::QValueAxis(m_chart);

    qint64 minBal = points.first().balance;
    qint64 maxBal = points.first().balance;

    for (int i = 0; i < points.size(); ++i) {
        const BalancePoint &pt = points.at(i);
        series->append(i, static_cast<qreal>(pt.balance));
        axisX->append(pt.date.toString(QStringLiteral("MM/yy")), i);
        if (pt.balance < minBal) {
            minBal = pt.balance;
        }
        if (pt.balance > maxBal) {
            maxBal = pt.balance;
        }
    }

    const qint64 margin = (maxBal == minBal) ? 10000 : ((maxBal - minBal) / 10 + 1);
    axisX->setRange(0, points.size() > 1 ? (points.size() - 1) : 1);
    axisY->setRange(static_cast<qreal>(minBal - margin), static_cast<qreal>(maxBal + margin));
    axisY->setLabelFormat(QStringLiteral("%.0f"));

    m_chart->addSeries(series);
    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
}
