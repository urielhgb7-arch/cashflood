/**
 * @file TransactionDialog.h
 * @brief Dialogue modernisé de saisie de transaction : slider glissant Dépense/Revenu,
 *        calendrier complet Année/Mois/Semaine/Jour et pastilles d'étiquettes.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_TRANSACTIONDIALOG_H
#define CASHFLOOD_VIEWS_TRANSACTIONDIALOG_H

#include "models/Transaction.h"

#include <QDialog>
#include <QLabel>
#include <QList>

class AppContext;
class KindSliderWidget;
class QComboBox;
class QLineEdit;
class QPushButton;
class QSpinBox;
class RichDateEdit;

/**
 * @brief Saisit ou édite une transaction avec switch glissant et pastilles cliquables.
 */
class TransactionDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TransactionDialog(AppContext &context,
                               const Transaction &transaction = Transaction(),
                               QWidget *parent = nullptr);

    Transaction result() const;

private slots:
    void populateCategoriesForKind();
    void updateBalanceHint();
    void onSaveClicked();

private:
    AppContext &m_context;
    Transaction m_initial;
    KindSliderWidget *m_kindSlider = nullptr;
    QComboBox *m_accountCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QSpinBox *m_amountSpin = nullptr;
    RichDateEdit *m_dateEdit = nullptr;
    QLineEdit *m_descriptionEdit = nullptr;
    QLabel *m_balanceHintLabel = nullptr;
    QList<QPushButton *> m_tagChips;
};

#endif // CASHFLOOD_VIEWS_TRANSACTIONDIALOG_H
