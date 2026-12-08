/**
 * @file DashboardView.h
 * @brief Tableau de bord éditorial 60/30/10 : KPI, Reste à vivre, Score Santé et Heatmap GitHub.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_DASHBOARDVIEW_H
#define CASHFLOOD_VIEWS_DASHBOARDVIEW_H

#include "models/Enums.h"

#include <QWidget>

class AppContext;
class BalanceLineChart;
class CategoryPieChart;
class GitHubHeatmapWidget;
class QFrame;
class QHBoxLayout;
class QLabel;

class DashboardView : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardView(AppContext &context, QWidget *parent = nullptr);

signals:
    void requestAddTransaction();
    void requestOpenAccounts();
    void requestLoadDemo();

public slots:
    void refresh();

private:
    void rebuildAccountStrip();
    void refreshHeatmap(int year);
    void applyThemeToCharts(ThemeMode mode);

    AppContext &m_context;
    QLabel *m_subtitleLabel = nullptr;
    QFrame *m_welcomeBanner = nullptr;
    QLabel *m_totalBalanceLabel = nullptr;
    QLabel *m_accountsCountLabel = nullptr;
    QLabel *m_safeToSpendLabel = nullptr;
    QLabel *m_healthScoreLabel = nullptr;
    QLabel *m_monthIncomeLabel = nullptr;
    QLabel *m_monthExpenseLabel = nullptr;
    QLabel *m_alertsLabel = nullptr;
    QHBoxLayout *m_accountsStripLayout = nullptr;
    CategoryPieChart *m_pieChart = nullptr;
    BalanceLineChart *m_lineChart = nullptr;
    GitHubHeatmapWidget *m_heatmap = nullptr;
};

#endif // CASHFLOOD_VIEWS_DASHBOARDVIEW_H
