/**
 * @file ThemeManager.cpp
 * @brief Implémentation du chargement dynamique des thèmes QSS (B1).
 * @author Groupe 08
 */

#include "views/ThemeManager.h"

#include "services/SettingsService.h"
#include "utils/AppInfo.h"

#include <QApplication>
#include <QFile>

ThemeManager::ThemeManager(SettingsService &settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    connect(&m_settings, &SettingsService::themeModeChanged,
            this, &ThemeManager::apply);
}

void ThemeManager::apply(ThemeMode mode)
{
    AppInfo::ensureResourcesLoaded();
    m_currentMode = mode;

    const QString qssPath = (mode == ThemeMode::Dark)
                                ? QStringLiteral(":/themes/dark.qss")
                                : QStringLiteral(":/themes/light.qss");

    QFile file(qssPath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text) && qApp != nullptr) {
        qApp->setStyleSheet(QString::fromUtf8(file.readAll()));
    }
}

void ThemeManager::toggle()
{
    const ThemeMode next = (m_currentMode == ThemeMode::Light) ? ThemeMode::Dark : ThemeMode::Light;
    m_settings.setThemeMode(next);
}

ThemeMode ThemeManager::currentMode() const
{
    return m_currentMode;
}
