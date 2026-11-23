/**
 * @file SettingsService.cpp
 * @brief Implémentation des réglages persistés en SQLite (B1).
 * @author Groupe 08
 */

#include "services/SettingsService.h"

#include "db/SettingsRepository.h"

#include <QDir>

namespace {

const QString kKeyTheme = QStringLiteral("theme");
const QString kKeyLastDirectory = QStringLiteral("last_directory");

} // namespace

SettingsService::SettingsService(SettingsRepository &settingsRepo, QObject *parent)
    : QObject(parent)
    , m_settingsRepo(settingsRepo)
{
}

ThemeMode SettingsService::themeMode() const
{
    const QString stored = m_settingsRepo.value(kKeyTheme, toString(ThemeMode::Light));
    return themeModeFromString(stored);
}

bool SettingsService::setThemeMode(ThemeMode mode)
{
    if (!m_settingsRepo.setValue(kKeyTheme, toString(mode))) {
        return false;
    }
    emit themeModeChanged(mode);
    return true;
}

QString SettingsService::lastDirectory() const
{
    return m_settingsRepo.value(kKeyLastDirectory, QDir::homePath());
}

bool SettingsService::setLastDirectory(const QString &path)
{
    return m_settingsRepo.setValue(kKeyLastDirectory, path);
}

QString SettingsService::value(const QString &key, const QString &defaultValue) const
{
    return m_settingsRepo.value(key, defaultValue);
}

bool SettingsService::setValue(const QString &key, const QString &value)
{
    return m_settingsRepo.setValue(key, value);
}
