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
class QComboBox;
class QLineEdit;
class QListWidget;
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
    void reloadRules();

private:
    AppContext &m_context;
    CategoryTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QLineEdit *m_ruleKeywordEdit = nullptr;
    QComboBox *m_ruleCategoryCombo = nullptr;
    QListWidget *m_rulesList = nullptr;
};

#endif // CASHFLOOD_VIEWS_CATEGORYVIEW_H
