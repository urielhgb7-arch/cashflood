/**
 * @file BudgetView.h
 * @brief Vue de suivi des budgets avec tableau et barres de progression colorées (F4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_BUDGETVIEW_H
#define CASHFLOOD_VIEWS_BUDGETVIEW_H

#include <QWidget>

class AppContext;
class BudgetTableModel;
class QTableView;
class QVBoxLayout;

class BudgetView : public QWidget
{
    Q_OBJECT

public:
    explicit BudgetView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();
    void rebuildProgressCards();

private:
    AppContext &m_context;
    BudgetTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QVBoxLayout *m_cardsLayout = nullptr;
};

#endif // CASHFLOOD_VIEWS_BUDGETVIEW_H
