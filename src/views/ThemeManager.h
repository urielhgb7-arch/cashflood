/**
 * @file ThemeManager.h
 * @brief Gestionnaire de thème QSS 60/30/10 Volt Chartreuse, polices embarquées et texture grain.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_THEMEMANAGER_H
#define CASHFLOOD_VIEWS_THEMEMANAGER_H

#include "models/Enums.h"

#include <QObject>
#include <QPixmap>

class SettingsService;

/**
 * @brief Charge les polices Outfit / DM Sans / IBM Plex Mono, applique light.qss ou dark.qss
 *        et fournit la tuile de grain mat pour le fond 60%.
 */
class ThemeManager : public QObject
{
    Q_OBJECT

public:
    explicit ThemeManager(SettingsService &settings, QObject *parent = nullptr);

    void apply(ThemeMode mode);
    void toggle();
    ThemeMode currentMode() const;

    static void ensureFontsLoaded();
    static QPixmap grainTile(bool dark);

private:
    SettingsService &m_settings;
    ThemeMode m_currentMode = ThemeMode::Light;
};

#endif // CASHFLOOD_VIEWS_THEMEMANAGER_H
