/**
 * @file BudgetBarChart.cpp
 * @brief Implémentation du graphique en barres Budget vs Dépensé adaptatif clair/sombre (B2).
 * @author Groupe 08
 */

#include "views/BudgetBarChart.h"

#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>
#include <QBrush>
#include <QColor>
#include <QFont>
#include <QPainter>
#include <QVBoxLayout>

BudgetBarChart::BudgetBarChart(QWidget *parent)
    : QWidget(parent)
{
    m_chart = new QtCharts::QChart();
    m_chart->setTitle(QStringLiteral("Budgets : Plafond vs Dépensé"));
    m_chart->setBackgroundVisible(false);
    m_chart->setMargins(QMargins(6, 6, 6, 6));
    m_chart->setAnimationOptions(QtCharts::QChart::SeriesAnimations);

    QFont titleFont;
    titleFont.setPointSize(11);
    titleFont.setBold(true);
    m_chart->setTitleFont(titleFont);

    m_chartView = new QtCharts::QChartView(m_chart, this);
    m_chartView->setRenderHint(QPainter::Antialiasing, true);
    m_chartView->setStyleSheet(QStringLiteral("background: transparent; border: none;"));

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
        applyTheme(m_themeMode);
        return;
    }

    auto *limitSet = new QtCharts::QBarSet(QStringLiteral("Plafond"));
    limitSet->setColor(QColor(QStringLiteral("#0EA5E9")));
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

    applyTheme(m_themeMode);
}

void BudgetBarChart::applyTheme(ThemeMode mode)
{
    m_themeMode = mode;
    const bool dark = (mode == ThemeMode::Dark);
    const QColor titleCol = dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B"));
    const QColor labelCol = dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#71717A"));
    const QColor gridCol = dark ? QColor(QStringLiteral("#1F2937")) : QColor(QStringLiteral("#E4E4E7"));

    m_chart->setTitleBrush(QBrush(titleCol));
    m_chart->legend()->setLabelColor(titleCol);
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        axis->setLabelsColor(labelCol);
        axis->setGridLineColor(gridCol);
        axis->setLinePenColor(gridCol);
    }
}
