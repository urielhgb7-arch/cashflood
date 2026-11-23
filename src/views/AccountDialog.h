/**
 * @file AccountDialog.h
 * @brief Dialogue de création et de modification d'un compte financier (F2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_ACCOUNTDIALOG_H
#define CASHFLOOD_VIEWS_ACCOUNTDIALOG_H

#include "models/Account.h"

#include <QDialog>

class QComboBox;
class QLineEdit;
class QPushButton;
class QSpinBox;

/**
 * @brief Permet de saisir le nom, le type, le solde initial, la devise et la couleur d'un compte.
 */
class AccountDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AccountDialog(const Account &account = Account(), QWidget *parent = nullptr);

    Account result() const;

private:
    void updateColorButton();

    Account m_initial;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_typeCombo = nullptr;
    QSpinBox *m_initialBalanceSpin = nullptr;
    QLineEdit *m_currencyEdit = nullptr;
    QPushButton *m_colorBtn = nullptr;
    QString m_color;
};

#endif // CASHFLOOD_VIEWS_ACCOUNTDIALOG_H
