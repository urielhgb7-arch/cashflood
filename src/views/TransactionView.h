/**
 * @file TransactionView.h
 * @brief Vue principale de gestion et de filtrage des transactions avec regroupement animé (F1, F5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_TRANSACTIONVIEW_H
#define CASHFLOOD_VIEWS_TRANSACTIONVIEW_H

#include <QList>
#include <QWidget>

class AppContext;
class FilterBar;
class QButtonGroup;
class QLabel;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QTableView;
class TransactionFilterProxyModel;
class TransactionTableModel;

/**
 * @brief Combine FilterBar, le tableau encadré de transactions (liste simple ou groupes animés),
 *        les transferts entre comptes et les actions CRUD avec confirmation.
 */
class TransactionView : public QWidget
{
    Q_OBJECT

public:
    explicit TransactionView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onTransfer();
    void onEdit();
    void onDelete();
    void rebuildGroupedView();
    void syncSelectionButtons();

private:
    enum GroupMode {
        GroupByMonth = 0,
        GroupByCategory = 1,
        GroupByAccount = 2,
        GroupByKind = 3,
        FlatTable = 4
    };

    int selectedSourceRow() const;

    AppContext &m_context;
    FilterBar *m_filterBar = nullptr;
    TransactionTableModel *m_model = nullptr;
    TransactionFilterProxyModel *m_proxy = nullptr;
    QTableView *m_table = nullptr;
    QStackedWidget *m_contentStack = nullptr;
    QScrollArea *m_groupsScroll = nullptr;
    QWidget *m_groupsContainer = nullptr;
    QButtonGroup *m_groupModeButtons = nullptr;
    QLabel *m_countBadge = nullptr;
    QPushButton *m_editBtn = nullptr;
    QPushButton *m_deleteBtn = nullptr;

    GroupMode m_groupMode = GroupByMonth;
    int m_selectedGroupTxId = 0;
    QList<QWidget *> m_groupRowWidgets;
};

#endif // CASHFLOOD_VIEWS_TRANSACTIONVIEW_H
