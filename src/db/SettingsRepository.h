/**
 * @file SettingsRepository.h
 * @brief Accès SQLite clé/valeur pour les préférences utilisateur persistantes (B1).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_SETTINGSREPOSITORY_H
#define CASHFLOOD_DB_SETTINGSREPOSITORY_H

#include <QString>

class DatabaseManager;

/**
 * @brief Persiste les réglages légers de l'application (thème, dernier dossier, valeurs suivies)
 *        dans la table settings conservée lors d'une réinitialisation des données.
 */
class SettingsRepository
{
public:
    explicit SettingsRepository(DatabaseManager &dbManager);

    QString value(const QString &key, const QString &defaultValue = QString()) const;
    bool setValue(const QString &key, const QString &value);
    bool remove(const QString &key);
    QString lastError() const;

private:
    DatabaseManager &m_dbManager;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_DB_SETTINGSREPOSITORY_H
