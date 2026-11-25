/**
 * @file DebtBarChart.cpp
 * @brief Implémentation du graphique en barres Dettes (Réglé vs Reste) adaptatif clair/sombre.
 * @author Groupe 08
 */

#include "views/DebtBarChart.h"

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

DebtBarChart::DebtBarChart(QWidget *parent)
    : QWidget(parent)
{
    m_chart = new QtCharts::QChart();
    m_chart->setTitle(QStringLiteral("Dettes & Créances : Réglé vs Reste"));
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

void DebtBarChart::setData(const QList<Debt> &debts)
{
    m_chart->removeAllSeries();
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        m_chart->removeAxis(axis);
    }

    if (debts.isEmpty()) {
        applyTheme(m_themeMode);
        return;
    }

    auto *paidSet = new QtCharts::QBarSet(QStringLiteral("Déjà réglé"));
    paidSet->setColor(QColor(QStringLiteral("#10B981")));
    auto *remSet = new QtCharts::QBarSet(QStringLiteral("Reste dû"));
    remSet->setColor(QColor(QStringLiteral("#EF4444")));

    QStringList names;
    qint64 maxVal = 0;

    // Affiche jusqu'à 8 éléments pour garder des étiquettes lisibles
    const int limit = qMin(debts.size(), 8);
    for (int i = 0; i < limit; ++i) {
        const Debt &d = debts.at(i);
        QString label = d.title;
        if (label.size() > 14) {
            label = label.left(13) + QStringLiteral("…");
        }
        names.append(label);
        const qint64 paid = qMin(d.paidAmount, d.totalAmount);
        const qint64 rem = d.remainingAmount();
        *paidSet << static_cast<qreal>(paid);
        *remSet << static_cast<qreal>(rem);
        maxVal = qMax(maxVal, qMax(paid, rem));
    }

    auto *series = new QtCharts::QBarSeries(m_chart);
    series->append(paidSet);
    series->append(remSet);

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

void DebtBarChart::applyTheme(ThemeMode mode)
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
