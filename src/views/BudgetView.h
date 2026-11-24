/**
 * @file BudgetView.h
 * @brief Vue unifiée des budgets avec jauges intégrées dans le tableau (zéro redondance) (F4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_BUDGETVIEW_H
#define CASHFLOOD_VIEWS_BUDGETVIEW_H

#include <QWidget>

class AppContext;
class BudgetTableModel;
class QPushButton;
class QTableView;

class BudgetView : public QWidget
{
    Q_OBJECT

public:
    explicit BudgetView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();
    void updateActionButtons();

private:
    AppContext &m_context;
    BudgetTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QPushButton *m_editBtn = nullptr;
    QPushButton *m_deleteBtn = nullptr;
};

#endif // CASHFLOOD_VIEWS_BUDGETVIEW_H
