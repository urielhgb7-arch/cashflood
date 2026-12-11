/**
 * @file SettingsService.cpp
 * @brief Implémentation des réglages persistés en SQLite, mode discret et hachage PIN salé.
 * @author Groupe 08
 */

#include "services/SettingsService.h"

#include "db/SettingsRepository.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>

namespace {

const QString kKeyTheme = QStringLiteral("theme");
const QString kKeyThemePreset = QStringLiteral("theme_preset");
const QString kKeyGrainLevel = QStringLiteral("grain_level");
const QString kKeyAutoStartup = QStringLiteral("auto_generate_startup");
const QString kKeyDefaultCurrency = QStringLiteral("default_currency");
const QString kKeyLastDirectory = QStringLiteral("last_directory");
const QString kKeyDesktopNotifications = QStringLiteral("notifications_enabled");
const QString kKeyPrivacyMode = QStringLiteral("privacy_mode");
const QString kKeyPinSalt = QStringLiteral("security_pin_salt");
const QString kKeyPinHash = QStringLiteral("security_pin_hash");
const QString kKeySavingsBuckets = QStringLiteral("savings_buckets");
const QString kKeyAutoCatRules = QStringLiteral("auto_cat_rules");

QByteArray hashPinWithSalt(const QByteArray &salt, const QString &pin)
{
    // Derive par iterations SHA-256 pour ralentir une attaque hors ligne sur cashflood.db
    QByteArray digest = salt + pin.toUtf8();
    for (int i = 0; i < 4096; ++i) {
        digest = QCryptographicHash::hash(digest + salt, QCryptographicHash::Sha256);
    }
    return digest.toHex();
}

bool constantTimeEquals(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size()) {
        return false;
    }
    unsigned char diff = 0;
    for (int i = 0; i < a.size(); ++i) {
        diff |= static_cast<unsigned char>(a.at(i) ^ b.at(i));
    }
    return diff == 0;
}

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

QString SettingsService::themePreset() const
{
    const QString v = m_settingsRepo.value(kKeyThemePreset, QStringLiteral("volt")).trimmed().toLower();
    if (v == QStringLiteral("sapphire") || v == QStringLiteral("emerald")) {
        return v;
    }
    return QStringLiteral("volt");
}

bool SettingsService::setThemePreset(const QString &presetId)
{
    const QString normalized = (presetId == QStringLiteral("sapphire") || presetId == QStringLiteral("emerald"))
                                   ? presetId
                                   : QStringLiteral("volt");
    if (!m_settingsRepo.setValue(kKeyThemePreset, normalized)) {
        return false;
    }
    emit themePresetChanged(normalized);
    return true;
}

int SettingsService::grainLevel() const
{
    bool ok = false;
    const int lvl = m_settingsRepo.value(kKeyGrainLevel, QStringLiteral("1")).toInt(&ok);
    return ok ? qBound(0, lvl, 2) : 1;
}

bool SettingsService::setGrainLevel(int level)
{
    const int clamped = qBound(0, level, 2);
    if (!m_settingsRepo.setValue(kKeyGrainLevel, QString::number(clamped))) {
        return false;
    }
    emit grainLevelChanged(clamped);
    return true;
}

bool SettingsService::autoGenerateOnStartup() const
{
    return m_settingsRepo.value(kKeyAutoStartup, QStringLiteral("1")) != QStringLiteral("0");
}

bool SettingsService::setAutoGenerateOnStartup(bool enabled)
{
    return m_settingsRepo.setValue(kKeyAutoStartup, enabled ? QStringLiteral("1") : QStringLiteral("0"));
}

QString SettingsService::defaultCurrency() const
{
    const QString c = m_settingsRepo.value(kKeyDefaultCurrency, QStringLiteral("XOF")).trimmed().toUpper();
    return c.isEmpty() ? QStringLiteral("XOF") : c;
}

bool SettingsService::setDefaultCurrency(const QString &currency)
{
    return m_settingsRepo.setValue(kKeyDefaultCurrency, currency.trimmed().toUpper());
}

QString SettingsService::lastDirectory() const
{
    return m_settingsRepo.value(kKeyLastDirectory, QDir::homePath());
}

bool SettingsService::setLastDirectory(const QString &path)
{
    return m_settingsRepo.setValue(kKeyLastDirectory, path);
}

bool SettingsService::desktopNotificationsEnabled() const
{
    const QString raw = m_settingsRepo.value(kKeyDesktopNotifications, QStringLiteral("true"));
    return raw != QStringLiteral("false") && raw != QStringLiteral("0");
}

bool SettingsService::setDesktopNotificationsEnabled(bool enabled)
{
    return m_settingsRepo.setValue(kKeyDesktopNotifications,
                                   enabled ? QStringLiteral("true") : QStringLiteral("false"));
}

bool SettingsService::privacyModeEnabled() const
{
    const QString raw = m_settingsRepo.value(kKeyPrivacyMode, QStringLiteral("false"));
    return raw == QStringLiteral("true") || raw == QStringLiteral("1");
}

bool SettingsService::setPrivacyModeEnabled(bool enabled)
{
    if (!m_settingsRepo.setValue(kKeyPrivacyMode,
                                 enabled ? QStringLiteral("true") : QStringLiteral("false"))) {
        return false;
    }
    emit privacyModeChanged(enabled);
    return true;
}

bool SettingsService::hasPinLock() const
{
    return !m_settingsRepo.value(kKeyPinSalt).isEmpty()
           && !m_settingsRepo.value(kKeyPinHash).isEmpty();
}

bool SettingsService::setPinCode(const QString &pin)
{
    if (pin.trimmed().size() < 4) {
        return false;
    }
    QByteArray salt(16, Qt::Uninitialized);
    for (int i = 0; i < salt.size(); ++i) {
        salt[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    }
    const QByteArray saltHex = salt.toHex();
    const QByteArray hashHex = hashPinWithSalt(saltHex, pin.trimmed());
    return m_settingsRepo.setValue(kKeyPinSalt, QString::fromLatin1(saltHex))
           && m_settingsRepo.setValue(kKeyPinHash, QString::fromLatin1(hashHex));
}

bool SettingsService::verifyPinCode(const QString &pin) const
{
    if (!hasPinLock()) {
        return true;
    }
    const QByteArray saltHex = m_settingsRepo.value(kKeyPinSalt).toLatin1();
    const QByteArray storedHash = m_settingsRepo.value(kKeyPinHash).toLatin1();
    const QByteArray candidate = hashPinWithSalt(saltHex, pin.trimmed());
    return constantTimeEquals(storedHash, candidate);
}

bool SettingsService::clearPinCode()
{
    return m_settingsRepo.setValue(kKeyPinSalt, QString())
           && m_settingsRepo.setValue(kKeyPinHash, QString());
}

QList<SavingsBucket> SettingsService::savingsBuckets() const
{
    QList<SavingsBucket> out;
    const QString raw = m_settingsRepo.value(kKeySavingsBuckets);
    if (raw.trimmed().isEmpty()) {
        return out;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8());
    for (const QJsonValue &val : doc.array()) {
        const QJsonObject o = val.toObject();
        SavingsBucket b;
        b.name = o.value(QStringLiteral("name")).toString().trimmed();
        b.targetAmount = static_cast<qint64>(o.value(QStringLiteral("target")).toDouble(0.0));
        b.currentAmount = static_cast<qint64>(o.value(QStringLiteral("current")).toDouble(0.0));
        if (!b.name.isEmpty() && b.targetAmount > 0) {
            out.append(b);
        }
    }
    return out;
}

bool SettingsService::saveSavingsBuckets(const QList<SavingsBucket> &buckets)
{
    QJsonArray arr;
    for (const SavingsBucket &b : buckets) {
        if (b.name.trimmed().isEmpty() || b.targetAmount <= 0) {
            continue;
        }
        QJsonObject o;
        o.insert(QStringLiteral("name"), b.name.trimmed());
        o.insert(QStringLiteral("target"), static_cast<double>(b.targetAmount));
        o.insert(QStringLiteral("current"), static_cast<double>(qMax<qint64>(0, b.currentAmount)));
        arr.append(o);
    }
    return m_settingsRepo.setValue(
        kKeySavingsBuckets, QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
}

QList<AutoCategoryRule> SettingsService::autoCategoryRules() const
{
    QList<AutoCategoryRule> out;
    const QString raw = m_settingsRepo.value(kKeyAutoCatRules);
    if (raw.trimmed().isEmpty()) {
        return out;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8());
    for (const QJsonValue &val : doc.array()) {
        const QJsonObject o = val.toObject();
        AutoCategoryRule r;
        r.keyword = o.value(QStringLiteral("keyword")).toString().trimmed();
        r.categoryId = o.value(QStringLiteral("categoryId")).toInt(0);
        if (!r.keyword.isEmpty() && r.categoryId > 0) {
            out.append(r);
        }
    }
    return out;
}

bool SettingsService::saveAutoCategoryRules(const QList<AutoCategoryRule> &rules)
{
    QJsonArray arr;
    for (const AutoCategoryRule &r : rules) {
        if (r.keyword.trimmed().isEmpty() || r.categoryId <= 0) {
            continue;
        }
        QJsonObject o;
        o.insert(QStringLiteral("keyword"), r.keyword.trimmed());
        o.insert(QStringLiteral("categoryId"), r.categoryId);
        arr.append(o);
    }
    return m_settingsRepo.setValue(
        kKeyAutoCatRules, QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
}

int SettingsService::matchCategoryForDescription(const QString &description) const
{
    const QString clean = description.trimmed();
    if (clean.isEmpty()) {
        return 0;
    }
    for (const AutoCategoryRule &r : autoCategoryRules()) {
        if (clean.contains(r.keyword, Qt::CaseInsensitive)) {
            return r.categoryId;
        }
    }
    return 0;
}

QString SettingsService::value(const QString &key, const QString &defaultValue) const
{
    return m_settingsRepo.value(key, defaultValue);
}

bool SettingsService::setValue(const QString &key, const QString &value)
{
    return m_settingsRepo.setValue(key, value);
}
