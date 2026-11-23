/**
 * @file SettingsDialog.cpp
 * @brief Implémentation du dialogue des préférences (B1).
 * @author Groupe 08
 */

#include "views/SettingsDialog.h"

#include "services/AppContext.h"
#include "services/SettingsService.h"
#include "views/ThemeManager.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(AppContext &context,
                               ThemeManager &themeManager,
                               QWidget *parent)
    : QDialog(parent)
    , m_context(context)
    , m_themeManager(themeManager)
{
    setWindowTitle(QStringLiteral("Paramètres"));
    setMinimumWidth(340);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_themeCombo = new QComboBox(this);
    m_themeCombo->addItem(QStringLiteral("Thème clair"), static_cast<int>(ThemeMode::Light));
    m_themeCombo->addItem(QStringLiteral("Thème sombre"), static_cast<int>(ThemeMode::Dark));
    m_themeCombo->setCurrentIndex(m_themeManager.currentMode() == ThemeMode::Dark ? 1 : 0);

    form->addRow(QStringLiteral("Apparence :"), m_themeCombo);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        const auto mode = static_cast<ThemeMode>(m_themeCombo->currentData().toInt());
        m_context.settings().setThemeMode(mode);
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addLayout(form);
    layout->addWidget(buttons);
}
