/**
 * @file BudgetDialog.h
 * @brief Dialogue de création et d'édition d'un budget multi-catégories (F4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_BUDGETDIALOG_H
#define CASHFLOOD_VIEWS_BUDGETDIALOG_H

#include "models/Budget.h"

#include <QDialog>

class AppContext;
class QCheckBox;
class QComboBox;
class RichDateEdit;
class QLineEdit;
class QListWidget;
class QSpinBox;

class BudgetDialog : public QDialog
{
    Q_OBJECT

public:
    BudgetDialog(AppContext &context,
                 const Budget &budget = Budget(),
                 QWidget *parent = nullptr);

    Budget result() const;

private:
    Budget m_initial;
    QLineEdit *m_nameEdit = nullptr;
    QSpinBox *m_limitSpin = nullptr;
    QComboBox *m_periodCombo = nullptr;
    RichDateEdit *m_startDateEdit = nullptr;
    QCheckBox *m_activeCheck = nullptr;
    QListWidget *m_categoriesList = nullptr;
};

#endif // CASHFLOOD_VIEWS_BUDGETDIALOG_H
