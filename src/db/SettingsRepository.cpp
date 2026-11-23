/**
 * @file SettingsRepository.cpp
 * @brief Implémentation des requêtes préparées SQLite pour la table settings.
 * @author Groupe 08
 */

#include "db/SettingsRepository.h"

#include "db/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

SettingsRepository::SettingsRepository(DatabaseManager &dbManager)
    : m_dbManager(dbManager)
{
}

QString SettingsRepository::value(const QString &key, const QString &defaultValue) const
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("SELECT value FROM settings WHERE key = :key"));
    query.bindValue(QStringLiteral(":key"), key);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture du paramètre '%1' : %2")
                          .arg(key, query.lastError().text());
        return defaultValue;
    }

    if (!query.next()) {
        return defaultValue;
    }

    return query.value(0).toString();
}

bool SettingsRepository::setValue(const QString &key, const QString &value)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "INSERT OR REPLACE INTO settings (key, value) VALUES (:key, :value)"));
    query.bindValue(QStringLiteral(":key"), key);
    query.bindValue(QStringLiteral(":value"), value);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible d'enregistrer le paramètre '%1' : %2")
                          .arg(key, query.lastError().text());
        return false;
    }

    return true;
}

bool SettingsRepository::remove(const QString &key)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("DELETE FROM settings WHERE key = :key"));
    query.bindValue(QStringLiteral(":key"), key);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de supprimer le paramètre '%1' : %2")
                          .arg(key, query.lastError().text());
        return false;
    }

    return true;
}

QString SettingsRepository::lastError() const
{
    return m_lastError;
}
