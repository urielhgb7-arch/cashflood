/**
 * @file CategoryPieChart.cpp
 * @brief Implémentation du camembert (donut) par catégorie adaptatif clair/sombre (B2).
 * @author Groupe 08
 */

#include "views/CategoryPieChart.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QBrush>
#include <QColor>
#include <QFont>
#include <QPainter>
#include <QVBoxLayout>

CategoryPieChart::CategoryPieChart(QWidget *parent)
    : QWidget(parent)
{
    m_chart = new QtCharts::QChart();
    m_chart->legend()->setAlignment(Qt::AlignRight);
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

void CategoryPieChart::setData(const QList<CategoryTotal> &totals, const QString &title)
{
    m_chart->removeAllSeries();
    m_chart->setTitle(title);

    auto *series = new QtCharts::QPieSeries(m_chart);
    // Effet anneau (donut) plus léger et moderne qu'un camembert plein
    series->setHoleSize(0.42);

    for (const CategoryTotal &item : totals) {
        if (item.total <= 0) {
            continue;
        }
        QtCharts::QPieSlice *slice = series->append(item.categoryName, static_cast<qreal>(item.total));
        const QColor c(item.color);
        if (c.isValid()) {
            slice->setColor(c);
        }
        slice->setBorderWidth(2);
        slice->setBorderColor(m_themeMode == ThemeMode::Dark ? QColor(QStringLiteral("#111827"))
                                                             : QColor(QStringLiteral("#FFFFFF")));
    }

    if (series->count() == 0) {
        auto *emptySlice = series->append(QStringLiteral("Aucune donnée"), 1.0);
        emptySlice->setColor(m_themeMode == ThemeMode::Dark ? QColor(QStringLiteral("#334155"))
                                                            : QColor(QStringLiteral("#E4E4E7")));
        emptySlice->setBorderWidth(0);
    }

    m_chart->addSeries(series);
    applyTheme(m_themeMode);
}

void CategoryPieChart::applyTheme(ThemeMode mode)
{
    m_themeMode = mode;
    const bool dark = (mode == ThemeMode::Dark);
    const QColor textCol = dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B"));
    const QColor borderCol = dark ? QColor(QStringLiteral("#111827")) : QColor(QStringLiteral("#FFFFFF"));

    m_chart->setTitleBrush(QBrush(textCol));
    m_chart->legend()->setLabelColor(textCol);

    for (QtCharts::QAbstractSeries *s : m_chart->series()) {
        if (auto *pie = qobject_cast<QtCharts::QPieSeries *>(s)) {
            for (QtCharts::QPieSlice *slice : pie->slices()) {
                slice->setBorderColor(borderCol);
            }
        }
    }
}
