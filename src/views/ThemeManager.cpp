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
    connect(&m_settings, &SettingsService::themePresetChanged,
            this, &ThemeManager::applyPreset);
}

QList<ThemePresetInfo> ThemeManager::availablePresets()
{
    return {
        {
            QStringLiteral("volt"),
            QStringLiteral("Volt Chartreuse"),
            QStringLiteral("Basalte & Volt vif"),
            QStringLiteral("#D4F026"),
            QStringLiteral("#B7D312"),
            QStringLiteral("#C3DF15"),
            QStringLiteral("#0E1102"),
            QStringLiteral("#EDF8A8"),
            QStringLiteral("#E2FA3A"),
            QStringLiteral("#C5DD1E"),
            QStringLiteral("#ECFC6B"),
            QStringLiteral("#0C0F02"),
            QStringLiteral("#2B3312")
        },
        {
            QStringLiteral("sapphire"),
            QStringLiteral("Saphir & Ivoire"),
            QStringLiteral("Banque privée sobre"),
            QStringLiteral("#2563EB"),
            QStringLiteral("#1D4ED8"),
            QStringLiteral("#1D4ED8"),
            QStringLiteral("#FFFFFF"),
            QStringLiteral("#DBEAFE"),
            QStringLiteral("#60A5FA"),
            QStringLiteral("#3B82F6"),
            QStringLiteral("#93C5FD"),
            QStringLiteral("#091326"),
            QStringLiteral("#172554")
        },
        {
            QStringLiteral("emerald"),
            QStringLiteral("Émeraude Studio"),
            QStringLiteral("Fintech organique"),
            QStringLiteral("#10B981"),
            QStringLiteral("#059669"),
            QStringLiteral("#059669"),
            QStringLiteral("#FFFFFF"),
            QStringLiteral("#D1FAE5"),
            QStringLiteral("#34D399"),
            QStringLiteral("#10B981"),
            QStringLiteral("#6EE7B7"),
            QStringLiteral("#042F2E"),
            QStringLiteral("#064E3B")
        }
    };
}

ThemePresetInfo ThemeManager::presetInfoFor(const QString &presetId)
{
    const QList<ThemePresetInfo> list = availablePresets();
    for (const ThemePresetInfo &p : list) {
        if (p.id == presetId) {
            return p;
        }
    }
    return list.first();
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

QPixmap ThemeManager::grainTile(bool dark, int grainLevel)
{
    const int lvl = qBound(0, grainLevel, 2);
    static QPixmap s_tiles[2][3];
    QPixmap &target = s_tiles[dark ? 1 : 0][lvl];
    if (!target.isNull()) {
        return target;
    }

    const int size = 160;
    QImage img(size, size, QImage::Format_RGB32);
    const int baseR = dark ? 11 : 239;
    const int baseG = dark ? 12 : 239;
    const int baseB = dark ? 9  : 233;
    const int amplitude = (lvl == 0) ? 0 : (lvl == 1 ? (dark ? 12 : 14) : (dark ? 22 : 26));
    quint32 seed = dark ? 0x9E3779B9u : 0x517CC1B7u;

    for (int y = 0; y < size; ++y) {
        QRgb *row = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < size; ++x) {
            const int n = static_cast<int>(nextGrainLcg(seed));
            const int delta = (amplitude == 0) ? 0 : ((n - 128) * amplitude) / 128;
            const int r = qBound(0, baseR + delta, 255);
            const int g = qBound(0, baseG + delta, 255);
            const int b = qBound(0, baseB + delta - (amplitude == 0 ? 0 : 1), 255);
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
        QString qss = QString::fromUtf8(file.readAll());
        const ThemePresetInfo preset = presetInfoFor(m_settings.themePreset());
        if (preset.id != QStringLiteral("volt")) {
            if (mode == ThemeMode::Dark) {
                qss.replace(QStringLiteral("#E2FA3A"), preset.darkAccent, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#C5DD1E"), preset.darkAccentBorder, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#ECFC6B"), preset.darkAccentHover, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#0C0F02"), preset.darkAccentInk, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#2B3312"), preset.darkTint, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#2F3715"), preset.darkTint, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#262C14"), preset.darkTint, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#262C19"), preset.darkTint, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#212619"), preset.darkTint, Qt::CaseInsensitive);
            } else {
                qss.replace(QStringLiteral("#D4F026"), preset.lightAccent, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#B7D312"), preset.lightAccentBorder, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#C3DF15"), preset.lightAccentHover, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#9EB909"), preset.lightAccentBorder, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#B4CE0D"), preset.lightAccentBorder, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#EDF8A8"), preset.lightTint, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#F5FAD1"), preset.lightTint, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#E7F68B"), preset.lightTint, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#EFF8BA"), preset.lightTint, Qt::CaseInsensitive);
                qss.replace(QStringLiteral("#0E1102"), preset.lightAccentInk, Qt::CaseInsensitive);
            }
        }
        qApp->setStyleSheet(qss);
    }
}

void ThemeManager::applyPreset(const QString &presetId)
{
    Q_UNUSED(presetId)
    apply(m_currentMode);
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

QString ThemeManager::currentPresetId() const
{
    return m_settings.themePreset();
}

ThemePresetInfo ThemeManager::currentPresetInfo() const
{
    return presetInfoFor(m_settings.themePreset());
}
