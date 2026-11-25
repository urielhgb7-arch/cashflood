/**
 * @file SettingsDialog.cpp
 * @brief Implémentation du dialogue des préférences (B1).
 * @author Groupe 08
 */

#include "views/SettingsDialog.h"

#include "services/AppContext.h"
#include "services/SettingsService.h"
#include "views/ThemeManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(AppContext &context,
                               ThemeManager &themeManager,
                               QWidget *parent)
    : QDialog(parent)
    , m_context(context)
    , m_themeManager(themeManager)
{
    setWindowTitle(QStringLiteral("Paramètres"));
    setMinimumWidth(380);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_themeCombo = new QComboBox(this);
    m_themeCombo->addItem(QStringLiteral("Thème clair"), static_cast<int>(ThemeMode::Light));
    m_themeCombo->addItem(QStringLiteral("Thème sombre"), static_cast<int>(ThemeMode::Dark));
    m_themeCombo->setCurrentIndex(m_themeManager.currentMode() == ThemeMode::Dark ? 1 : 0);

    m_desktopNotifCheck = new QCheckBox(QStringLiteral("Activer les notifications PC (système)"), this);
    m_desktopNotifCheck->setChecked(m_context.settings().desktopNotificationsEnabled());

    auto *testNotifBtn = new QPushButton(QStringLiteral("Tester une notification"), this);
    connect(testNotifBtn, &QPushButton::clicked, this, [this]() {
        m_context.settings().setDesktopNotificationsEnabled(m_desktopNotifCheck->isChecked());
        m_context.pushNotification(
            QStringLiteral("Ca$hfl00d · Notifications actives"),
            QStringLiteral("Vous recevrez des alertes PC après vos PDF, budgets ou dettes soldées."));
    });

    auto *notifRow = new QHBoxLayout();
    notifRow->addWidget(m_desktopNotifCheck, 1);
    notifRow->addWidget(testNotifBtn);

    form->addRow(QStringLiteral("Apparence :"), m_themeCombo);
    form->addRow(QStringLiteral("Alertes PC :"), notifRow);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        const auto mode = static_cast<ThemeMode>(m_themeCombo->currentData().toInt());
        m_context.settings().setThemeMode(mode);
        m_context.settings().setDesktopNotificationsEnabled(m_desktopNotifCheck->isChecked());
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addLayout(form);
    layout->addWidget(buttons);
}
