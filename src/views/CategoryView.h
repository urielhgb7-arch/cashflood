/**
 * @file CategoryView.h
 * @brief Vue de gestion des catégories de revenus et dépenses (F3, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_CATEGORYVIEW_H
#define CASHFLOOD_VIEWS_CATEGORYVIEW_H

#include <QWidget>

class AppContext;
class CategoryTableModel;
class QTableView;

class CategoryView : public QWidget
{
    Q_OBJECT

public:
    explicit CategoryView(AppContext &context, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();

private:
    AppContext &m_context;
    CategoryTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
};

#endif // CASHFLOOD_VIEWS_CATEGORYVIEW_H
