/**
 * @file RecurringView.h
 * @brief Vue de gestion des transactions récurrentes et du déclenchement des échéances dues (B5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_RECURRINGVIEW_H
#define CASHFLOOD_VIEWS_RECURRINGVIEW_H

#include <QWidget>

class AppContext;
class QLabel;
class QTableView;
class RecurringTableModel;

class RecurringView : public QWidget
{
    Q_OBJECT

public:
    explicit RecurringView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();
    void onGenerateDue();
    void updateRadar();

private:
    AppContext &m_context;
    RecurringTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QLabel *m_radarLabel = nullptr;
};

#endif // CASHFLOOD_VIEWS_RECURRINGVIEW_H
