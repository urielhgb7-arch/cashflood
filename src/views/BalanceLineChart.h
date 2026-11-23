/**
 * @file BalanceLineChart.h
 * @brief Graphique courbe d'évolution chronologique du solde adaptatif clair/sombre (B2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_BALANCELINECHART_H
#define CASHFLOOD_VIEWS_BALANCELINECHART_H

#include "models/BalancePoint.h"
#include "models/Enums.h"

#include <QList>
#include <QString>
#include <QWidget>

namespace QtCharts {
class QChart;
class QChartView;
} // namespace QtCharts

class BalanceLineChart : public QWidget
{
    Q_OBJECT

public:
    explicit BalanceLineChart(QWidget *parent = nullptr);

    void setData(const QList<BalancePoint> &points,
                 const QString &title = QStringLiteral("Évolution du solde"));
    void applyTheme(ThemeMode mode);

private:
    QtCharts::QChart *m_chart = nullptr;
    QtCharts::QChartView *m_chartView = nullptr;
    ThemeMode m_themeMode = ThemeMode::Light;
};

#endif // CASHFLOOD_VIEWS_BALANCELINECHART_H
