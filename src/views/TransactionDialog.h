/**
 * @file TransactionDialog.h
 * @brief Dialogue de création et de modification d'une transaction (F1, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_TRANSACTIONDIALOG_H
#define CASHFLOOD_VIEWS_TRANSACTIONDIALOG_H

#include "models/Transaction.h"

#include <QDialog>

class AppContext;
class QComboBox;
class QDateEdit;
class QLineEdit;
class QListWidget;
class QSpinBox;

/**
 * @brief Saisit ou édite les champs d'une transaction (compte, catégorie, sens, montant, date, libellé, étiquettes).
 */
class TransactionDialog : public QDialog
{
    Q_OBJECT

public:
    TransactionDialog(AppContext &context,
                      const Transaction &transaction = Transaction(),
                      QWidget *parent = nullptr);

    Transaction result() const;

private:
    void populateCategoriesForKind();

    AppContext &m_context;
    Transaction m_initial;
    QComboBox *m_accountCombo = nullptr;
    QComboBox *m_kindCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QSpinBox *m_amountSpin = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    QLineEdit *m_descriptionEdit = nullptr;
    QListWidget *m_tagsList = nullptr;
};

#endif // CASHFLOOD_VIEWS_TRANSACTIONDIALOG_H
