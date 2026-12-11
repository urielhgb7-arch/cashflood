/**
 * @file TransferDialog.h
 * @brief Dialogue de transfert entre comptes (virement immédiat et planification automatique).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_TRANSFERDIALOG_H
#define CASHFLOOD_VIEWS_TRANSFERDIALOG_H

#include <QDialog>

class AmountStepperWidget;
class AppContext;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTabWidget;
class QTableWidget;
class RichDateEdit;

/**
 * @brief Permet d'effectuer un virement immédiat entre deux comptes avec aperçu
 *        des soldes résultants, et de gérer les virements automatiques périodiques.
 */
class TransferDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief Construit la fenêtre de virement compte à compte.
     * @param context Contexte applicatif partagé.
     * @param parent Fenêtre parente.
     * @param initialFromAccountId Compte source présélectionné (0 = premier).
     */
    explicit TransferDialog(AppContext &context,
                            QWidget *parent = nullptr,
                            int initialFromAccountId = 0);

private slots:
    void swapAccounts();
    void updatePreview();
    void applyFraction(double fraction);
    void onExecuteTransfer();
    void reloadAutoTransfers();
    void onToggleSelectedAuto();
    void onDeleteSelectedAuto();
    void onRunDueAutoTransfers();

private:
    AppContext &m_context;
    QTabWidget *m_tabs = nullptr;
    QComboBox *m_fromCombo = nullptr;
    QComboBox *m_toCombo = nullptr;
    QLabel *m_fromAfterLabel = nullptr;
    QLabel *m_toAfterLabel = nullptr;
    QLabel *m_warningLabel = nullptr;
    AmountStepperWidget *m_amountStepper = nullptr;
    RichDateEdit *m_dateEdit = nullptr;
    QLineEdit *m_descEdit = nullptr;
    QCheckBox *m_autoCheck = nullptr;
    QComboBox *m_freqCombo = nullptr;
    QCheckBox *m_hasEndCheck = nullptr;
    RichDateEdit *m_endDateEdit = nullptr;
    QPushButton *m_confirmBtn = nullptr;

    QTableWidget *m_autoTable = nullptr;
    QPushButton *m_toggleAutoBtn = nullptr;
    QPushButton *m_deleteAutoBtn = nullptr;
};

#endif // CASHFLOOD_VIEWS_TRANSFERDIALOG_H
