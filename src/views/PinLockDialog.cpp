/**
 * @file PinLockDialog.cpp
 * @brief Implémentation du dialogue de code PIN local salé.
 * @author Groupe 08
 */

#include "views/PinLockDialog.h"

#include "services/SettingsService.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

PinLockDialog::PinLockDialog(SettingsService &settings, Mode mode, QWidget *parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_mode(mode)
{
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setWindowTitle(mode == Mode::Unlock
                       ? QStringLiteral("Ca$hfl00d - Coffre verrouillé")
                       : QStringLiteral("Configurer le code PIN local"));
    setMinimumWidth(340);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(10);

    auto *title = new QLabel(mode == Mode::Unlock
                                ? QStringLiteral("Entrez votre code PIN pour déverrouiller vos données locales.")
                                : QStringLiteral("Choisissez un code PIN (minimum 4 chiffres) pour protéger l'ouverture."),
                            this);
    title->setWordWrap(true);

    m_pinEdit = new QLineEdit(this);
    m_pinEdit->setEchoMode(QLineEdit::Password);
    m_pinEdit->setPlaceholderText(QStringLiteral("Code PIN (min. 4 caractères)"));

    layout->addWidget(title);
    layout->addWidget(m_pinEdit);

    if (mode == Mode::Configure) {
        m_confirmEdit = new QLineEdit(this);
        m_confirmEdit->setEchoMode(QLineEdit::Password);
        m_confirmEdit->setPlaceholderText(QStringLiteral("Confirmez le code PIN"));
        layout->addWidget(m_confirmEdit);
    }

    m_errorLabel = new QLabel(this);
    m_errorLabel->setProperty("alertState", QStringLiteral("warn"));
    m_errorLabel->setVisible(false);
    layout->addWidget(m_errorLabel);

    auto *buttons = new QDialogButtonBox(this);
    QPushButton *okBtn = buttons->addButton(
        mode == Mode::Unlock ? QStringLiteral("Déverrouiller") : QStringLiteral("Enregistrer"),
        QDialogButtonBox::AcceptRole);
    okBtn->setProperty("primary", true);

    if (mode == Mode::Configure && m_settings.hasPinLock()) {
        QPushButton *disableBtn = buttons->addButton(QStringLiteral("Supprimer le PIN"), QDialogButtonBox::DestructiveRole);
        disableBtn->setProperty("danger", true);
        connect(disableBtn, &QPushButton::clicked, this, [this]() {
            m_settings.clearPinCode();
            accept();
        });
    }

    buttons->addButton(mode == Mode::Unlock ? QStringLiteral("Quitter") : QStringLiteral("Annuler"),
                       QDialogButtonBox::RejectRole);

    connect(buttons, &QDialogButtonBox::accepted, this, &PinLockDialog::onConfirm);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    m_pinEdit->setFocus();
}

void PinLockDialog::onConfirm()
{
    const QString pin = m_pinEdit->text().trimmed();
    if (m_mode == Mode::Unlock) {
        if (m_settings.verifyPinCode(pin)) {
            accept();
            return;
        }
        m_errorLabel->setText(QStringLiteral("Code PIN incorrect."));
        m_errorLabel->setVisible(true);
        m_pinEdit->clear();
        m_pinEdit->setFocus();
        return;
    }

    if (pin.size() < 4) {
        m_errorLabel->setText(QStringLiteral("Le code PIN doit contenir au moins 4 caractères."));
        m_errorLabel->setVisible(true);
        return;
    }
    if (m_confirmEdit != nullptr && pin != m_confirmEdit->text().trimmed()) {
        m_errorLabel->setText(QStringLiteral("Les deux codes PIN ne correspondent pas."));
        m_errorLabel->setVisible(true);
        return;
    }
    if (!m_settings.setPinCode(pin)) {
        m_errorLabel->setText(QStringLiteral("Impossible d'enregistrer le code PIN."));
        m_errorLabel->setVisible(true);
        return;
    }
    accept();
}
