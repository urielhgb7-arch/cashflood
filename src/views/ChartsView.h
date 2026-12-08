/**
 * @file ChartsView.h
 * @brief Vue analytique complète : Camembert, Solde, Budgets, Dettes, Heatmap GitHub, Sankey et FIRE.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_CHARTSVIEW_H
#define CASHFLOOD_VIEWS_CHARTSVIEW_H

#include <QWidget>

class AppContext;
class BalanceLineChart;
class BudgetBarChart;
class CategoryPieChart;
class DebtBarChart;
class GitHubHeatmapWidget;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QSpinBox;
class RichDateEdit;
class SankeyFlowWidget;

class ChartsView : public QWidget
{
    Q_OBJECT

public:
    explicit ChartsView(AppContext &context, QWidget *parent = nullptr);

public slots:
    void refresh();

private:
    void refreshHeatmap(int year);
    void updateFireProjection();

    AppContext &m_context;
    RichDateEdit *m_fromEdit = nullptr;
    RichDateEdit *m_toEdit = nullptr;
    QComboBox *m_accountCombo = nullptr;
    QComboBox *m_pieKindCombo = nullptr;
    CategoryPieChart *m_pieChart = nullptr;
    BalanceLineChart *m_lineChart = nullptr;
    BudgetBarChart *m_barChart = nullptr;
    DebtBarChart *m_debtChart = nullptr;
    GitHubHeatmapWidget *m_heatmap = nullptr;
    SankeyFlowWidget *m_sankey = nullptr;
    QSpinBox *m_fireMonthlySpin = nullptr;
    QDoubleSpinBox *m_fireRateSpin = nullptr;
    QSpinBox *m_fireYearsSpin = nullptr;
    QLabel *m_fireResultLabel = nullptr;
};

#endif // CASHFLOOD_VIEWS_CHARTSVIEW_H
