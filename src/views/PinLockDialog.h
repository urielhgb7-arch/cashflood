/**
 * @file PinLockDialog.h
 * @brief Dialogue modal de verrouillage ou configuration du code PIN local.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_PINLOCKDIALOG_H
#define CASHFLOOD_VIEWS_PINLOCKDIALOG_H

#include <QDialog>

class SettingsService;
class QLabel;
class QLineEdit;

/**
 * @brief Vérifie le code PIN local au démarrage ou permet de le définir / désactiver dans les réglages.
 */
class PinLockDialog : public QDialog
{
    Q_OBJECT

public:
    enum class Mode
    {
        Unlock,
        Configure
    };

    explicit PinLockDialog(SettingsService &settings, Mode mode, QWidget *parent = nullptr);

private slots:
    void onConfirm();

private:
    SettingsService &m_settings;
    Mode m_mode;
    QLineEdit *m_pinEdit = nullptr;
    QLineEdit *m_confirmEdit = nullptr;
    QLabel *m_errorLabel = nullptr;
};

#endif // CASHFLOOD_VIEWS_PINLOCKDIALOG_H
