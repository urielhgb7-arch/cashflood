/**
 * @file CategoryView.h
 * @brief Vue des catégories et constructeur de règles "Si" par glisser-déposer (F3, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_CATEGORYVIEW_H
#define CASHFLOOD_VIEWS_CATEGORYVIEW_H

#include <QLabel>
#include <QWidget>

class AppContext;
class CategoryTableModel;
class QLineEdit;
class QListWidget;
class QTableView;

/**
 * @brief Gère les catégories et permet de créer des règles d'auto-catégorisation par glisser-déposer.
 */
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
    void onKeywordDroppedOnCategory(const QString &keyword, int categoryId, const QString &catName);

private:
    void populateKeywordBank();

    AppContext &m_context;
    CategoryTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QLineEdit *m_ruleKeywordEdit = nullptr;
    QListWidget *m_keywordDragList = nullptr;
    QListWidget *m_categoryDropList = nullptr;
    QListWidget *m_rulesList = nullptr;
    QLabel *m_ruleStatusLabel = nullptr;
};

#endif // CASHFLOOD_VIEWS_CATEGORYVIEW_H
