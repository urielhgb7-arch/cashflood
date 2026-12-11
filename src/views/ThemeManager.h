/**
 * @file ThemeManager.h
 * @brief Gestionnaire de thème QSS 60/30/10 Volt Chartreuse, polices embarquées et texture grain.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_VIEWS_THEMEMANAGER_H
#define CASHFLOOD_VIEWS_THEMEMANAGER_H

#include "models/Enums.h"

#include <QColor>
#include <QList>
#include <QObject>
#include <QPixmap>
#include <QString>

class SettingsService;

/**
 * @brief Définition visuelle complète d'un thème couleur Ca$hfl00d (Clair & Sombre).
 */
struct ThemePresetInfo
{
    QString id;
    QString name;
    QString subtitle;
    QString lightAccent;
    QString lightAccentBorder;
    QString lightAccentHover;
    QString lightAccentInk;
    QString lightTint;
    QString darkAccent;
    QString darkAccentBorder;
    QString darkAccentHover;
    QString darkAccentInk;
    QString darkTint;
};

/**
 * @brief Charge les polices Outfit / DM Sans / IBM Plex Mono, applique light.qss ou dark.qss
 *        personnalisés selon le thème choisi et fournit la tuile de grain mat.
 */
class ThemeManager : public QObject
{
    Q_OBJECT

public:
    explicit ThemeManager(SettingsService &settings, QObject *parent = nullptr);

    void apply(ThemeMode mode);
    void applyPreset(const QString &presetId);
    void toggle();
    ThemeMode currentMode() const;
    QString currentPresetId() const;
    ThemePresetInfo currentPresetInfo() const;

    static QList<ThemePresetInfo> availablePresets();
    static ThemePresetInfo presetInfoFor(const QString &presetId);
    static void ensureFontsLoaded();
    static QPixmap grainTile(bool dark, int grainLevel = 1);

private:
    SettingsService &m_settings;
    ThemeMode m_currentMode = ThemeMode::Light;
};

#endif // CASHFLOOD_VIEWS_THEMEMANAGER_H
