/**
 * @file SettingsService.h
 * @brief Service de gestion des préférences persistantes (thème, dernier dossier, symboles suivis) (B1).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_SETTINGSSERVICE_H
#define CASHFLOOD_SERVICES_SETTINGSSERVICE_H

#include "models/Enums.h"

#include <QObject>
#include <QString>

class SettingsRepository;

/**
 * @brief Encapsule les clés de configuration de l'application et notifie les changements de thème.
 */
class SettingsService : public QObject
{
    Q_OBJECT

public:
    explicit SettingsService(SettingsRepository &settingsRepo, QObject *parent = nullptr);

    ThemeMode themeMode() const;
    bool setThemeMode(ThemeMode mode);

    QString lastDirectory() const;
    bool setLastDirectory(const QString &path);

    bool desktopNotificationsEnabled() const;
    bool setDesktopNotificationsEnabled(bool enabled);

    QString value(const QString &key, const QString &defaultValue = QString()) const;
    bool setValue(const QString &key, const QString &value);

signals:
    void themeModeChanged(ThemeMode mode);

private:
    SettingsRepository &m_settingsRepo;
};

#endif // CASHFLOOD_SERVICES_SETTINGSSERVICE_H
