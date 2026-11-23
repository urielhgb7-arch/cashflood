/**
 * @file CategoryDialog.h
 * @brief Dialogue de création et de modification d'une catégorie colorée (F3, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_CATEGORYDIALOG_H
#define CASHFLOOD_VIEWS_CATEGORYDIALOG_H

#include "models/Category.h"

#include <QDialog>

class QComboBox;
class QLineEdit;
class QPushButton;

class CategoryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CategoryDialog(const Category &category = Category(), QWidget *parent = nullptr);

    Category result() const;

private:
    void updateColorButton();

    Category m_initial;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_kindCombo = nullptr;
    QPushButton *m_colorBtn = nullptr;
    QLineEdit *m_iconEdit = nullptr;
    QString m_color;
};

#endif // CASHFLOOD_VIEWS_CATEGORYDIALOG_H
