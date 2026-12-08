/**
 * @file DebtView.h
 * @brief Vue dédiée à la gestion et au règlement des dettes et créances avec graphique.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_DEBTVIEW_H
#define CASHFLOOD_VIEWS_DEBTVIEW_H

#include "models/Debt.h"

#include <QList>
#include <QWidget>

class AppContext;
class DebtBarChart;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

/**
 * @brief Permet de créer, suivre, filtrer, visualiser et régler des dettes ou créances.
 */
class DebtView : public QWidget
{
    Q_OBJECT

public:
    explicit DebtView(AppContext &context, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void onAddDebt();
    void onEditDebt();
    void onSettleDebt();
    void onDeleteDebt();
    void updateActionButtons();

private:
    int selectedDebtId() const;
    void updateOptimizer();

    AppContext &m_context;
    QLabel *m_payableLabel = nullptr;
    QLabel *m_payableSub = nullptr;
    QLabel *m_receivableLabel = nullptr;
    QLabel *m_receivableSub = nullptr;
    QLabel *m_settledLabel = nullptr;
    QLabel *m_overdueSub = nullptr;

    QButtonGroup *m_filterGroup = nullptr;
    QButtonGroup *m_optModeGroup = nullptr;
    QLabel *m_optimizerLabel = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QPushButton *m_settleBtn = nullptr;
    QPushButton *m_editBtn = nullptr;
    QPushButton *m_deleteBtn = nullptr;
    QTableWidget *m_table = nullptr;
    DebtBarChart *m_chart = nullptr;
    QList<Debt> m_currentDebts;
};

#endif // CASHFLOOD_VIEWS_DEBTVIEW_H
