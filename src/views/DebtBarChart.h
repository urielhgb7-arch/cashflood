/**
 * @file DebtBarChart.h
 * @brief Graphique en barres comparant montant réglé et reste dû pour les dettes et créances.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_DEBTBARCHART_H
#define CASHFLOOD_VIEWS_DEBTBARCHART_H

#include "models/Debt.h"
#include "models/Enums.h"

#include <QList>
#include <QWidget>

namespace QtCharts {
class QChart;
class QChartView;
} // namespace QtCharts

/**
 * @brief Affiche en barres groupées l'avancement des remboursements (Réglé vs Reste dû).
 */
class DebtBarChart : public QWidget
{
    Q_OBJECT

public:
    explicit DebtBarChart(QWidget *parent = nullptr);

    void setData(const QList<Debt> &debts);
    void applyTheme(ThemeMode mode);

private:
    QtCharts::QChart *m_chart = nullptr;
    QtCharts::QChartView *m_chartView = nullptr;
    ThemeMode m_themeMode = ThemeMode::Light;
};

#endif // CASHFLOOD_VIEWS_DEBTBARCHART_H
