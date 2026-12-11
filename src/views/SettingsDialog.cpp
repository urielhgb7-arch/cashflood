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
#include "views/UiIcons.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariant>

SettingsDialog::SettingsDialog(AppContext &context,
                               ThemeManager &themeManager,
                               QWidget *parent,
                               bool focusDanger)
    : QDialog(parent)
    , m_context(context)
    , m_themeManager(themeManager)
{
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setWindowTitle(focusDanger
                       ? QStringLiteral("Paramètres - Zone de danger")
                       : QStringLiteral("Paramètres"));
    setMinimumWidth(480);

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
    layout->addWidget(buildDangerZone(pinBtn, focusDanger));
    layout->addWidget(buttons);
}

/**
 * @brief Construit la section Zone de danger regroupant toutes les actions irréversibles.
 */
QGroupBox *SettingsDialog::buildDangerZone(QPushButton *pinBtn, bool focusDanger)
{
    auto *group = new QGroupBox(QStringLiteral("Zone de danger"), this);
    group->setObjectName(QStringLiteral("dangerZoneGroup"));

    auto *boxLayout = new QVBoxLayout(group);
    boxLayout->setSpacing(8);

    auto *warnLabel = new QLabel(
        QStringLiteral("Actions critiques et destructrices : chaque opération ci-dessous demande une confirmation."),
        group);
    warnLabel->setWordWrap(true);
    boxLayout->addWidget(warnLabel);

    const QColor dangerCol(QStringLiteral("#DC2626"));

    auto *resetBtn = new QPushButton(QStringLiteral("Réinitialiser toutes les données..."), group);
    resetBtn->setProperty("danger", true);
    resetBtn->setIcon(UiIcons::icon(UiIcons::Kind::Trash, dangerCol, 15));
    resetBtn->setToolTip(QStringLiteral("Supprime comptes, opérations, budgets, dettes, étiquettes et échéances."));
    connect(resetBtn, &QPushButton::clicked, this, &SettingsDialog::onResetAllData);

    auto *demoBtn = new QPushButton(QStringLiteral("Écraser par les données démo..."), group);
    demoBtn->setProperty("danger", true);
    demoBtn->setIcon(UiIcons::icon(UiIcons::Kind::Stocks, dangerCol, 15));
    demoBtn->setToolTip(QStringLiteral("Efface la base actuelle puis recharge le jeu de démonstration."));
    connect(demoBtn, &QPushButton::clicked, this, &SettingsDialog::onReplaceWithDemoData);

    auto *rulesBtn = new QPushButton(QStringLiteral("Effacer règles auto & tirelires..."), group);
    rulesBtn->setProperty("danger", true);
    rulesBtn->setIcon(UiIcons::icon(UiIcons::Kind::Categories, dangerCol, 15));
    rulesBtn->setToolTip(QStringLiteral("Supprime toutes les règles Si -> Alors et les tirelires enregistrées."));
    connect(rulesBtn, &QPushButton::clicked, this, &SettingsDialog::onClearRulesAndBuckets);

    auto *removePinBtn = new QPushButton(QStringLiteral("Supprimer le code PIN..."), group);
    removePinBtn->setProperty("danger", true);
    removePinBtn->setIcon(UiIcons::icon(UiIcons::Kind::Lock, dangerCol, 15));
    removePinBtn->setEnabled(m_context.settings().hasPinLock());
    removePinBtn->setToolTip(QStringLiteral("Désactive le verrouillage PIN local après vérification du code actuel."));
    connect(removePinBtn, &QPushButton::clicked, this, [this, pinBtn, removePinBtn]() {
        onRemovePinLock(pinBtn, removePinBtn);
    });

    auto *grid = new QGridLayout();
    grid->setSpacing(8);
    grid->addWidget(resetBtn, 0, 0);
    grid->addWidget(demoBtn, 0, 1);
    grid->addWidget(rulesBtn, 1, 0);
    grid->addWidget(removePinBtn, 1, 1);
    boxLayout->addLayout(grid);

    if (focusDanger) {
        resetBtn->setFocus();
    }
    return group;
}

/**
 * @brief Vide définitivement toutes les données financières après confirmation explicite.
 */
void SettingsDialog::onResetAllData()
{
    const auto answer = QMessageBox::warning(
        this,
        QStringLiteral("Réinitialiser toutes les données"),
        QStringLiteral("Cette action supprime définitivement tous vos comptes, transactions, budgets, "
                       "dettes, étiquettes et récurrences.\n\nVoulez-vous vraiment continuer ?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    if (!m_context.resetAllData()) {
        QMessageBox::critical(this, QStringLiteral("Erreur"), m_context.lastError());
        return;
    }
    m_context.pushNotification(QStringLiteral("Zone de danger"),
                               QStringLiteral("Toutes les données financières ont été réinitialisées."),
                               true);
    QMessageBox::information(this, QStringLiteral("Réinitialisation effectuée"),
                             QStringLiteral("La base locale a été remise à zéro."));
}

/**
 * @brief Écrase la base courante et recharge les données de démonstration intégrées.
 */
void SettingsDialog::onReplaceWithDemoData()
{
    const auto answer = QMessageBox::warning(
        this,
        QStringLiteral("Écraser par les données de démonstration"),
        QStringLiteral("Toutes vos données actuelles seront remplacées par le jeu de démonstration.\n\nContinuer ?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    if (!m_context.resetAllData() || !m_context.loadDemoData()) {
        QMessageBox::critical(this, QStringLiteral("Erreur"), m_context.lastError());
        return;
    }
    m_context.pushNotification(QStringLiteral("Données de démonstration"),
                               QStringLiteral("La base a été remplacée par le jeu de démonstration."),
                               false);
}

/**
 * @brief Supprime toutes les règles d'auto-catégorisation et tirelires d'épargne.
 */
void SettingsDialog::onClearRulesAndBuckets()
{
    const auto answer = QMessageBox::warning(
        this,
        QStringLiteral("Effacer règles et tirelires"),
        QStringLiteral("Supprimer toutes les règles automatiques et toutes les tirelires actives ?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    if (!m_context.settings().saveAutoCategoryRules({})
        || !m_context.settings().saveSavingsBuckets({})) {
        QMessageBox::critical(this, QStringLiteral("Erreur"),
                              QStringLiteral("Impossible d'effacer les paramètres enregistrés."));
        return;
    }
    QMessageBox::information(this, QStringLiteral("Suppression effectuée"),
                             QStringLiteral("Les règles automatiques et tirelires ont été effacées."));
}

/**
 * @brief Supprime le code PIN local après vérification du code existant.
 */
void SettingsDialog::onRemovePinLock(QPushButton *pinBtn, QPushButton *removePinBtn)
{
    if (!m_context.settings().hasPinLock()) {
        return;
    }
    PinLockDialog verifyDlg(m_context.settings(), PinLockDialog::Mode::Unlock, this);
    if (verifyDlg.exec() != QDialog::Accepted) {
        return;
    }
    if (!m_context.settings().clearPinCode()) {
        QMessageBox::critical(this, QStringLiteral("Erreur"),
                              QStringLiteral("Impossible de supprimer le code PIN."));
        return;
    }
    if (pinBtn != nullptr) {
        pinBtn->setText(QStringLiteral("Configurer un code PIN..."));
    }
    if (removePinBtn != nullptr) {
        removePinBtn->setEnabled(false);
    }
    QMessageBox::information(this, QStringLiteral("PIN supprimé"),
                             QStringLiteral("Le verrouillage par code PIN a été désactivé."));
}
