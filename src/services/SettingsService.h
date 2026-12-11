/**
 * @file SettingsService.h
 * @brief Service de gestion des préférences persistantes, mode discret et verrouillage PIN local.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_SETTINGSSERVICE_H
#define CASHFLOOD_SERVICES_SETTINGSSERVICE_H

#include "models/Enums.h"

#include <QList>
#include <QObject>
#include <QString>

class SettingsRepository;

/**
 * @brief Objectif d'épargne nommé (Tirelire Active) persisté en JSON dans les paramètres.
 */
struct SavingsBucket
{
    QString name;
    qint64 targetAmount = 0;
    qint64 currentAmount = 0;
};

/**
 * @brief Règle mot-clé vers catégorie cible pour l'auto-catégorisation des opérations.
 */
struct AutoCategoryRule
{
    QString keyword;
    int categoryId = 0;
};

/**
 * @brief Encapsule les clés de configuration de l'application, le mode discret et la sécurité PIN.
 */
class SettingsService : public QObject
{
    Q_OBJECT

public:
    explicit SettingsService(SettingsRepository &settingsRepo, QObject *parent = nullptr);

    ThemeMode themeMode() const;
    bool setThemeMode(ThemeMode mode);

    /** @brief Retourne l'identifiant du thème couleur actif ("volt", "sapphire" ou "emerald"). */
    QString themePreset() const;
    /** @brief Enregistre le thème couleur et notifie l'interface graphique. */
    bool setThemePreset(const QString &presetId);

    /** @brief Retourne le niveau de grain de fond (0 = aucun, 1 = subtil, 2 = prononcé). */
    int grainLevel() const;
    /** @brief Modifie l'intensité de la texture grainée et déclenche le rafraîchissement. */
    bool setGrainLevel(int level);

    /** @brief Indique si les récurrences et virements automatiques sont générés au démarrage. */
    bool autoGenerateOnStartup() const;
    /** @brief Active ou désactive la génération automatique au lancement. */
    bool setAutoGenerateOnStartup(bool enabled);

    /** @brief Devise d'affichage favorite ("XOF", "EUR", "USD", "GBP"). */
    QString defaultCurrency() const;
    /** @brief Enregistre la devise d'affichage favorite. */
    bool setDefaultCurrency(const QString &currency);

    QString lastDirectory() const;
    bool setLastDirectory(const QString &path);

    bool desktopNotificationsEnabled() const;
    bool setDesktopNotificationsEnabled(bool enabled);

    bool privacyModeEnabled() const;
    bool setPrivacyModeEnabled(bool enabled);

    bool hasPinLock() const;
    bool setPinCode(const QString &pin);
    bool verifyPinCode(const QString &pin) const;
    bool clearPinCode();

    QList<SavingsBucket> savingsBuckets() const;
    bool saveSavingsBuckets(const QList<SavingsBucket> &buckets);

    QList<AutoCategoryRule> autoCategoryRules() const;
    bool saveAutoCategoryRules(const QList<AutoCategoryRule> &rules);
    int matchCategoryForDescription(const QString &description) const;

    QString value(const QString &key, const QString &defaultValue = QString()) const;
    bool setValue(const QString &key, const QString &value);

signals:
    void themeModeChanged(ThemeMode mode);
    void themePresetChanged(const QString &presetId);
    void grainLevelChanged(int level);
    void privacyModeChanged(bool enabled);

private:
    SettingsRepository &m_settingsRepo;
};

#endif // CASHFLOOD_SERVICES_SETTINGSSERVICE_H
