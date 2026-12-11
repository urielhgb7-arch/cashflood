/**
 * @file DatabaseManager.cpp
 * @brief Implémentation du gestionnaire SQLite, des migrations PRAGMA user_version et de resetAll.
 * @author Groupe 08
 */

#include "db/DatabaseManager.h"

#include "utils/AppInfo.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QStringList>
#include <QUuid>
#include <QVariant>

namespace {

constexpr int kTargetSchemaVersion = 4;

} // namespace

DatabaseManager::DatabaseManager()
    : m_connectionName(QStringLiteral("cashflood_db_%1")
                           .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)))
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const QString &path)
{
    m_lastError.clear();

    // Fermeture préalable si une connexion était déjà ouverte sur cette instance
    if (m_isOpen) {
        close();
    }

    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        m_lastError = QStringLiteral("Le pilote Qt QSQLITE est indisponible.");
        return false;
    }

    // Création automatique du répertoire parent pour les bases sur disque (hors ":memory:")
    if (path != QStringLiteral(":memory:")) {
        const QFileInfo fileInfo(path);
        QDir parentDir = fileInfo.dir();
        if (!parentDir.exists() && !parentDir.mkpath(QStringLiteral("."))) {
            m_lastError = QStringLiteral("Impossible de créer le dossier de la base : %1")
                              .arg(parentDir.absolutePath());
            return false;
        }
    }

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(path);

    if (!db.open()) {
        m_lastError = QStringLiteral("Impossible d'ouvrir la base SQLite : %1")
                          .arg(db.lastError().text());
        QSqlDatabase::removeDatabase(m_connectionName);
        return false;
    }

    // Activation systématique des clés étrangères (désactivées par défaut sur SQLite)
    QSqlQuery pragmaQuery(db);
    if (!pragmaQuery.exec(QStringLiteral("PRAGMA foreign_keys = ON;"))) {
        m_lastError = QStringLiteral("Impossible d'activer les clés étrangères SQLite : %1")
                          .arg(pragmaQuery.lastError().text());
        db.close();
        QSqlDatabase::removeDatabase(m_connectionName);
        return false;
    }

    m_isOpen = true;
    return true;
}

void DatabaseManager::close()
{
    if (!m_isOpen && !QSqlDatabase::contains(m_connectionName)) {
        return;
    }

    // Portée dédiée afin que l'objet QSqlDatabase soit détruit avant removeDatabase()
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isOpen()) {
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(m_connectionName);
    m_isOpen = false;
}

bool DatabaseManager::isOpen() const
{
    return m_isOpen && QSqlDatabase::database(m_connectionName, false).isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName, false);
}

bool DatabaseManager::createSchema()
{
    m_lastError.clear();
    if (!isOpen()) {
        m_lastError = QStringLiteral("La base de données n'est pas ouverte.");
        return false;
    }

    AppInfo::ensureResourcesLoaded();

    int currentVersion = schemaVersion();
    if (currentVersion < 0) {
        return false;
    }

    // Migration 1 : schéma initial du socle (accounts, categories, transactions, budgets)
    if (currentVersion < 1) {
        QSqlDatabase db = database();
        if (!db.transaction()) {
            m_lastError = QStringLiteral("Impossible de démarrer la transaction de migration 001.");
            return false;
        }
        if (!executeSqlScript(AppInfo::initSqlResourcePath()) || !setSchemaVersion(1)) {
            db.rollback();
            return false;
        }
        if (!db.commit()) {
            m_lastError = QStringLiteral("Échec de validation de la migration 001 : %1")
                              .arg(db.lastError().text());
            db.rollback();
            return false;
        }
        currentVersion = 1;
    }

    // Migration 2 : extensions (étiquettes, transactions récurrentes, paramètres)
    if (currentVersion < 2) {
        QSqlDatabase db = database();
        if (!db.transaction()) {
            m_lastError = QStringLiteral("Impossible de démarrer la transaction de migration 002.");
            return false;
        }
        if (!executeSqlScript(AppInfo::extensionsSqlResourcePath())
            || !setSchemaVersion(2)) {
            db.rollback();
            return false;
        }
        if (!db.commit()) {
            m_lastError = QStringLiteral("Échec de validation de la migration 002 : %1")
                              .arg(db.lastError().text());
            db.rollback();
            return false;
        }
        currentVersion = 2;
    }

    // Migration 3 : dettes et créances
    if (currentVersion < 3) {
        QSqlDatabase db = database();
        if (!db.transaction()) {
            m_lastError = QStringLiteral("Impossible de démarrer la transaction de migration 003.");
            return false;
        }
        if (!executeSqlScript(AppInfo::debtsSqlResourcePath())
            || !setSchemaVersion(3)) {
            db.rollback();
            return false;
        }
        if (!db.commit()) {
            m_lastError = QStringLiteral("Échec de validation de la migration 003 : %1")
                              .arg(db.lastError().text());
            db.rollback();
            return false;
        }
        currentVersion = 3;
    }

    // Migration 4 : virements internes et transferts automatiques
    if (currentVersion < kTargetSchemaVersion) {
        QSqlDatabase db = database();
        if (!db.transaction()) {
            m_lastError = QStringLiteral("Impossible de démarrer la transaction de migration 004.");
            return false;
        }
        if (!executeSqlScript(AppInfo::transfersSqlResourcePath())
            || !setSchemaVersion(kTargetSchemaVersion)) {
            db.rollback();
            return false;
        }
        if (!db.commit()) {
            m_lastError = QStringLiteral("Échec de validation de la migration 004 : %1")
                              .arg(db.lastError().text());
            db.rollback();
            return false;
        }
    }

    return true;
}

bool DatabaseManager::resetAll()
{
    m_lastError.clear();
    if (!isOpen()) {
        m_lastError = QStringLiteral("La base de données n'est pas ouverte.");
        return false;
    }

    QSqlDatabase db = database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction de réinitialisation.");
        return false;
    }

    // Ordre de suppression respectant les clés étrangères ; la table settings est volontairement conservée
    const QStringList statements = {
        QStringLiteral("DELETE FROM transaction_tags"),
        QStringLiteral("DELETE FROM budget_categories"),
        QStringLiteral("DELETE FROM transactions"),
        QStringLiteral("DELETE FROM recurring_transactions"),
        QStringLiteral("DELETE FROM recurring_transfers"),
        QStringLiteral("DELETE FROM debts"),
        QStringLiteral("DELETE FROM budgets"),
        QStringLiteral("DELETE FROM tags"),
        QStringLiteral("DELETE FROM accounts"),
        QStringLiteral("DELETE FROM categories"),
        QStringLiteral("DELETE FROM sqlite_sequence WHERE name IN "
                       "('accounts', 'categories', 'transactions', 'budgets', 'tags', 'recurring_transactions', 'recurring_transfers', 'debts')"),
        QStringLiteral("INSERT INTO categories (id, name, kind, color, icon) "
                       "VALUES (1, 'Non catégorisé', 'both', '#64748B', 'tag')")
    };

    QSqlQuery query(db);
    for (const QString &sql : statements) {
        if (!query.exec(sql)) {
            m_lastError = QStringLiteral("Erreur lors de la réinitialisation : %1")
                              .arg(query.lastError().text());
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider la réinitialisation : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    return true;
}

bool DatabaseManager::loadDemoData()
{
    m_lastError.clear();
    if (!isOpen()) {
        m_lastError = QStringLiteral("La base de données n'est pas ouverte.");
        return false;
    }

    AppInfo::ensureResourcesLoaded();

    QSqlDatabase db = database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction des données de démonstration.");
        return false;
    }

    if (!executeSqlScript(AppInfo::demoDataSqlResourcePath())) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider les données de démonstration : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    return true;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

QString DatabaseManager::defaultDatabasePath()
{
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dataDir).filePath(QStringLiteral("cashflood.db"));
}

bool DatabaseManager::executeSqlScript(const QString &resourcePath)
{
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_lastError = QStringLiteral("Impossible de lire le script SQL embarqué : %1")
                          .arg(resourcePath);
        return false;
    }

    // Filtrage des commentaires "--" avant découpage sur ';' pour rester robuste
    const QString rawScript = QString::fromUtf8(file.readAll());
    QStringList cleanLines;
    const QStringList lines = rawScript.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (!line.trimmed().startsWith(QStringLiteral("--"))) {
            cleanLines.append(line);
        }
    }

    const QStringList statements =
        cleanLines.join(QLatin1Char('\n')).split(QLatin1Char(';'), QString::SkipEmptyParts);

    QSqlQuery query(database());
    for (const QString &rawStatement : statements) {
        const QString statement = rawStatement.trimmed();
        if (statement.isEmpty()) {
            continue;
        }
        if (!query.exec(statement)) {
            m_lastError = QStringLiteral("Erreur SQL dans %1 : %2")
                              .arg(resourcePath, query.lastError().text());
            return false;
        }
    }

    return true;
}

int DatabaseManager::schemaVersion() const
{
    QSqlQuery query(database());
    if (!query.exec(QStringLiteral("PRAGMA user_version")) || !query.next()) {
        return -1;
    }
    return query.value(0).toInt();
}

bool DatabaseManager::setSchemaVersion(int version)
{
    QSqlQuery query(database());
    if (!query.exec(QStringLiteral("PRAGMA user_version = %1").arg(version))) {
        m_lastError = QStringLiteral("Impossible de mettre à jour PRAGMA user_version : %1")
                          .arg(query.lastError().text());
        return false;
    }
    return true;
}
