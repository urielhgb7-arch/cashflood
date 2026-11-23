/**
 * @file BalanceLineChart.cpp
 * @brief Implémentation de la courbe d'évolution du solde adaptative clair/sombre (B2).
 * @author Groupe 08
 */

#include "views/BalanceLineChart.h"

#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QBrush>
#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPen>
#include <QVBoxLayout>

BalanceLineChart::BalanceLineChart(QWidget *parent)
    : QWidget(parent)
{
    m_chart = new QtCharts::QChart();
    m_chart->legend()->hide();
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

void BalanceLineChart::setData(const QList<BalancePoint> &points, const QString &title)
{
    m_chart->removeAllSeries();
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        m_chart->removeAxis(axis);
    }
    m_chart->setTitle(title);

    if (points.isEmpty()) {
        applyTheme(m_themeMode);
        return;
    }

    auto *series = new QtCharts::QLineSeries(m_chart);
    QPen linePen(QColor(QStringLiteral("#0D9488")), 2.6);
    series->setPen(linePen);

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

    applyTheme(m_themeMode);
}

void BalanceLineChart::applyTheme(ThemeMode mode)
{
    m_themeMode = mode;
    const bool dark = (mode == ThemeMode::Dark);
    const QColor titleCol = dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B"));
    const QColor labelCol = dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#71717A"));
    const QColor gridCol = dark ? QColor(QStringLiteral("#1F2937")) : QColor(QStringLiteral("#E4E4E7"));
    const QColor lineCol = dark ? QColor(QStringLiteral("#2DD4BF")) : QColor(QStringLiteral("#0D9488"));

    m_chart->setTitleBrush(QBrush(titleCol));
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        axis->setLabelsColor(labelCol);
        axis->setGridLineColor(gridCol);
        axis->setLinePenColor(gridCol);
    }
    for (QtCharts::QAbstractSeries *s : m_chart->series()) {
        if (auto *line = qobject_cast<QtCharts::QLineSeries *>(s)) {
            line->setPen(QPen(lineCol, 2.6));
        }
    }
}
