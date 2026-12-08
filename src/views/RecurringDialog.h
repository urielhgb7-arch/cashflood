/**
 * @file RecurringDialog.h
 * @brief Dialogue de création et de modification d'une transaction récurrente (B5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_RECURRINGDIALOG_H
#define CASHFLOOD_VIEWS_RECURRINGDIALOG_H

#include "models/RecurringTransaction.h"

#include <QDialog>

class AppContext;
class QCheckBox;
class QComboBox;
class RichDateEdit;
class QLineEdit;
class QSpinBox;

class RecurringDialog : public QDialog
{
    Q_OBJECT

public:
    RecurringDialog(AppContext &context,
                    const RecurringTransaction &recurring = RecurringTransaction(),
                    QWidget *parent = nullptr);

    RecurringTransaction result() const;

private:
    RecurringTransaction m_initial;
    QComboBox *m_accountCombo = nullptr;
    QComboBox *m_kindCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QSpinBox *m_amountSpin = nullptr;
    QLineEdit *m_descriptionEdit = nullptr;
    QComboBox *m_frequencyCombo = nullptr;
    RichDateEdit *m_nextDueEdit = nullptr;
    QCheckBox *m_hasEndDateCheck = nullptr;
    RichDateEdit *m_endDateEdit = nullptr;
    QCheckBox *m_activeCheck = nullptr;
};

#endif // CASHFLOOD_VIEWS_RECURRINGDIALOG_H
