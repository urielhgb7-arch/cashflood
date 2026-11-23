/**
 * @file DashboardView.h
 * @brief Tableau de bord synthétique (soldes, résumé du mois, alertes budgets, mini-graphiques) (B2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_DASHBOARDVIEW_H
#define CASHFLOOD_VIEWS_DASHBOARDVIEW_H

#include <QWidget>

class AppContext;
class BalanceLineChart;
class CategoryPieChart;
class QLabel;

class DashboardView : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardView(AppContext &context, QWidget *parent = nullptr);

public slots:
    void refresh();

private:
    AppContext &m_context;
    QLabel *m_totalBalanceLabel = nullptr;
    QLabel *m_monthIncomeLabel = nullptr;
    QLabel *m_monthExpenseLabel = nullptr;
    QLabel *m_monthNetLabel = nullptr;
    QLabel *m_alertsLabel = nullptr;
    CategoryPieChart *m_pieChart = nullptr;
    BalanceLineChart *m_lineChart = nullptr;
};

#endif // CASHFLOOD_VIEWS_DASHBOARDVIEW_H
