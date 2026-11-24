/**
 * @file TransactionView.h
 * @brief Vue principale de gestion et de filtrage des transactions (F1, F5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_TRANSACTIONVIEW_H
#define CASHFLOOD_VIEWS_TRANSACTIONVIEW_H

#include <QWidget>

class AppContext;
class FilterBar;
class QPushButton;
class QTableView;
class TransactionFilterProxyModel;
class TransactionTableModel;

/**
 * @brief Combine FilterBar, le tableau triable de transactions et les actions CRUD avec confirmation.
 */
class TransactionView : public QWidget
{
    Q_OBJECT

public:
    explicit TransactionView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();

private:
    int selectedSourceRow() const;

    AppContext &m_context;
    FilterBar *m_filterBar = nullptr;
    TransactionTableModel *m_model = nullptr;
    TransactionFilterProxyModel *m_proxy = nullptr;
    QTableView *m_table = nullptr;
    QPushButton *m_editBtn = nullptr;
    QPushButton *m_deleteBtn = nullptr;
};

#endif // CASHFLOOD_VIEWS_TRANSACTIONVIEW_H
