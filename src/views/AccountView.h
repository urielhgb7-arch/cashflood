/**
 * @file AccountView.h
 * @brief Vue de gestion des comptes avec glisser-déposer et solde consolidé (F2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_ACCOUNTVIEW_H
#define CASHFLOOD_VIEWS_ACCOUNTVIEW_H

#include <QWidget>

class AccountListModel;
class AppContext;
class QLabel;
class QListView;

/**
 * @brief Affiche les comptes réordonnables par glisser-déposer et leur solde calculé.
 */
class AccountView : public QWidget
{
    Q_OBJECT

public:
    explicit AccountView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();
    void updateTotalLabel();

private:
    AppContext &m_context;
    AccountListModel *m_model = nullptr;
    QListView *m_listView = nullptr;
    QLabel *m_totalLabel = nullptr;
};

#endif // CASHFLOOD_VIEWS_ACCOUNTVIEW_H
