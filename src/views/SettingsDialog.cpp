/**
 * @file SettingsDialog.cpp
 * @brief Implémentation du dialogue des préférences, mode discret et verrouillage PIN.
 * @author Groupe 08
 */

#include "views/SettingsDialog.h"

#include "services/AppContext.h"
#include "services/SettingsService.h"
#include "views/PinLockDialog.h"
#include "views/ThemeManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariant>

SettingsDialog::SettingsDialog(AppContext &context,
                               ThemeManager &themeManager,
                               QWidget *parent)
    : QDialog(parent)
    , m_context(context)
    , m_themeManager(themeManager)
{
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setWindowTitle(QStringLiteral("Paramètres"));
    setMinimumWidth(420);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_themeCombo = new QComboBox(this);
    m_themeCombo->addItem(QStringLiteral("Thème clair (Volt Chartreuse)"), static_cast<int>(ThemeMode::Light));
    m_themeCombo->addItem(QStringLiteral("Thème sombre (Volt Chartreuse)"), static_cast<int>(ThemeMode::Dark));
    m_themeCombo->setCurrentIndex(m_themeManager.currentMode() == ThemeMode::Dark ? 1 : 0);

    m_desktopNotifCheck = new QCheckBox(QStringLiteral("Activer les notifications PC (système)"), this);
    m_desktopNotifCheck->setChecked(m_context.settings().desktopNotificationsEnabled());

    auto *testNotifBtn = new QPushButton(QStringLiteral("Tester"), this);
    connect(testNotifBtn, &QPushButton::clicked, this, [this]() {
        m_context.settings().setDesktopNotificationsEnabled(m_desktopNotifCheck->isChecked());
        m_context.pushNotification(
            QStringLiteral("Ca$hfl00d : Notifications actives"),
            QStringLiteral("Vous recevrez des alertes PC après vos PDF, budgets ou dettes soldées."));
    });

    auto *notifRow = new QHBoxLayout();
    notifRow->addWidget(m_desktopNotifCheck, 1);
    notifRow->addWidget(testNotifBtn);

    auto *privacyCheck = new QCheckBox(QStringLiteral("Masquer les soldes au démarrage (Mode Discret Ctrl+H)"), this);
    privacyCheck->setChecked(m_context.settings().privacyModeEnabled());

    auto *pinBtn = new QPushButton(
        m_context.settings().hasPinLock()
            ? QStringLiteral("Modifier / Supprimer le PIN")
            : QStringLiteral("Configurer un code PIN..."),
        this);
    connect(pinBtn, &QPushButton::clicked, this, [this, pinBtn]() {
        PinLockDialog dlg(m_context.settings(), PinLockDialog::Mode::Configure, this);
        if (dlg.exec() == QDialog::Accepted) {
            pinBtn->setText(m_context.settings().hasPinLock()
                                ? QStringLiteral("Modifier / Supprimer le PIN")
                                : QStringLiteral("Configurer un code PIN..."));
        }
    });

    form->addRow(QStringLiteral("Apparence :"), m_themeCombo);
    form->addRow(QStringLiteral("Alertes PC :"), notifRow);
    form->addRow(QStringLiteral("Confidentialité :"), privacyCheck);
    form->addRow(QStringLiteral("Sécurité PIN :"), pinBtn);

    auto *buttons = new QDialogButtonBox(this);
    QPushButton *okBtn = buttons->addButton(QStringLiteral("Enregistrer"), QDialogButtonBox::AcceptRole);
    okBtn->setProperty("primary", true);
    buttons->addButton(QStringLiteral("Annuler"), QDialogButtonBox::RejectRole);

    connect(buttons, &QDialogButtonBox::accepted, this, [this, privacyCheck]() {
        const auto mode = static_cast<ThemeMode>(m_themeCombo->currentData().toInt());
        m_context.settings().setThemeMode(mode);
        m_context.settings().setDesktopNotificationsEnabled(m_desktopNotifCheck->isChecked());
        m_context.settings().setPrivacyModeEnabled(privacyCheck->isChecked());
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addLayout(form);
    layout->addWidget(buttons);
}
