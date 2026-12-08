/**
 * @file ThemeManager.cpp
 * @brief Chargement des polices Outfit / DM Sans / IBM Plex Mono, QSS et tuile de grain mat.
 * @author Groupe 08
 */

#include "views/ThemeManager.h"

#include "services/SettingsService.h"
#include "utils/AppInfo.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QImage>

namespace {

/**
 * @brief PRNG deterministe rapide pour generer une texture de grain mat reproductible sans lag.
 */
inline quint32 nextGrainLcg(quint32 &state)
{
    state = state * 1664525u + 1013904223u;
    return (state >> 16) & 0xFFu;
}

} // namespace

ThemeManager::ThemeManager(SettingsService &settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    ensureFontsLoaded();
    connect(&m_settings, &SettingsService::themeModeChanged,
            this, &ThemeManager::apply);
}

void ThemeManager::ensureFontsLoaded()
{
    static bool s_loaded = false;
    if (s_loaded) {
        return;
    }
    s_loaded = true;
    AppInfo::ensureResourcesLoaded();

    const QStringList fontPaths = {
        QStringLiteral(":/fonts/Outfit-Regular.ttf"),
        QStringLiteral(":/fonts/Outfit-SemiBold.ttf"),
        QStringLiteral(":/fonts/Outfit-Bold.ttf"),
        QStringLiteral(":/fonts/DMSans-Regular.ttf"),
        QStringLiteral(":/fonts/DMSans-Medium.ttf"),
        QStringLiteral(":/fonts/DMSans-Bold.ttf"),
        QStringLiteral(":/fonts/IBMPlexMono-Medium.ttf"),
        QStringLiteral(":/fonts/IBMPlexMono-Bold.ttf")
    };
    for (const QString &path : fontPaths) {
        QFontDatabase::addApplicationFont(path);
    }

    if (qApp != nullptr) {
        QFont base(QStringLiteral("DM Sans"));
        base.setPointSize(10);
        qApp->setFont(base);
    }
}

QPixmap ThemeManager::grainTile(bool dark)
{
    static QPixmap s_lightTile;
    static QPixmap s_darkTile;
    QPixmap &target = dark ? s_darkTile : s_lightTile;
    if (!target.isNull()) {
        return target;
    }

    const int size = 160;
    QImage img(size, size, QImage::Format_RGB32);
    const int baseR = dark ? 11 : 239;
    const int baseG = dark ? 12 : 239;
    const int baseB = dark ? 9  : 233;
    // Grain prononce sans alterer la lisibilite des cartes 30%
    const int amplitude = dark ? 22 : 26;
    quint32 seed = dark ? 0x9E3779B9u : 0x517CC1B7u;

    for (int y = 0; y < size; ++y) {
        QRgb *row = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < size; ++x) {
            const int n = static_cast<int>(nextGrainLcg(seed));
            const int delta = ((n - 128) * amplitude) / 128;
            const int r = qBound(0, baseR + delta, 255);
            const int g = qBound(0, baseG + delta, 255);
            const int b = qBound(0, baseB + delta - 1, 255);
            row[x] = qRgb(r, g, b);
        }
    }

    target = QPixmap::fromImage(img);
    return target;
}

void ThemeManager::apply(ThemeMode mode)
{
    ensureFontsLoaded();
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
