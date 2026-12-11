/**
 * @file SettingsView.h
 * @brief Page complète de paramètres accessible depuis le Dock : mini-écrans thèmes, sécurité et Zone de danger.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_SETTINGSVIEW_H
#define CASHFLOOD_VIEWS_SETTINGSVIEW_H

#include "models/Enums.h"

#include <QList>
#include <QWidget>

class AppContext;
class QCheckBox;
class QComboBox;
class QGroupBox;
class QPushButton;
class ThemeManager;

/**
 * @brief Vue intégrée des paramètres : apparence par mini-écrans, devise, automatisation, PIN et Zone de danger.
 */
class SettingsView : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief Construit la vue complète des paramètres.
     * @param context Contexte applicatif partagé.
     * @param themeManager Gestionnaire de thème actif.
     * @param parent Widget parent.
     */
    SettingsView(AppContext &context, ThemeManager &themeManager, QWidget *parent = nullptr);

    /** @brief Fait défiler la vue sur la Zone de danger rouge et met le focus dessus. */
    void focusDangerZone();

public slots:
    /** @brief Met à jour l'état visuel des mini-écrans et contrôles selon les paramètres courants. */
    void refreshState();

private slots:
    void onResetAllData();
    void onReplaceWithDemoData();
    void onClearRulesAndBuckets();
    void onRemovePinLock();

private:
    class ThemeMiniScreenCard;

    AppContext &m_context;
    ThemeManager &m_themeManager;

    QList<ThemeMiniScreenCard *> m_presetCards;
    QPushButton *m_lightBtn = nullptr;
    QPushButton *m_darkBtn = nullptr;
    QList<QPushButton *> m_grainBtns;
    QComboBox *m_currencyCombo = nullptr;
    QCheckBox *m_notifCheck = nullptr;
    QCheckBox *m_autoStartupCheck = nullptr;
    QCheckBox *m_privacyCheck = nullptr;
    QPushButton *m_pinBtn = nullptr;
    QPushButton *m_removePinBtn = nullptr;
    QGroupBox *m_dangerGroup = nullptr;
};

#endif // CASHFLOOD_VIEWS_SETTINGSVIEW_H
