/**
 * @file ThemeManager.h
 * @brief Gestionnaire d'application des feuilles de style QSS clair et sombre (B1).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_THEMEMANAGER_H
#define CASHFLOOD_VIEWS_THEMEMANAGER_H

#include "models/Enums.h"

#include <QObject>

class SettingsService;

/**
 * @brief Charge :/themes/light.qss ou :/themes/dark.qss sur qApp et synchronise avec SettingsService.
 */
class ThemeManager : public QObject
{
    Q_OBJECT

public:
    explicit ThemeManager(SettingsService &settings, QObject *parent = nullptr);

    void apply(ThemeMode mode);
    void toggle();
    ThemeMode currentMode() const;

private:
    SettingsService &m_settings;
    ThemeMode m_currentMode = ThemeMode::Light;
};

#endif // CASHFLOOD_VIEWS_THEMEMANAGER_H
