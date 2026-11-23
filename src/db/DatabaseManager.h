/**
 * @file DatabaseManager.h
 * @brief Gestionnaire central de connexion SQLite, de migrations versionnées et de réinitialisation.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_DATABASEMANAGER_H
#define CASHFLOOD_DB_DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QString>

/**
 * @brief Encapsule le cycle de vie de la base SQLite de l'application (socle + extensions).
 *        Chaque instance utilise un nom de connexion Qt unique afin de rester isolée dans les tests.
 */
class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    // Empêche la copie accidentelle d'un gestionnaire propriétaire d'une connexion Qt nommée
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    /**
     * @brief Ouvre la base SQLite au chemin fourni et active PRAGMA foreign_keys = ON.
     * @param path Chemin du fichier SQLite ou ":memory:" pour une base en mémoire.
     * @return true si l'ouverture et la configuration réussissent.
     */
    bool open(const QString &path = defaultDatabasePath());

    /**
     * @brief Ferme la connexion SQLite et libère la référence Qt correspondante.
     */
    void close();

    /**
     * @brief Indique si la connexion SQLite est actuellement ouverte et exploitable.
     * @return true si la base est ouverte.
     */
    bool isOpen() const;

    /**
     * @brief Renvoie l'objet QSqlDatabase associé à cette instance.
     * @return Connexion SQLite nommée (invalide si non ouverte).
     */
    QSqlDatabase database() const;

    /**
     * @brief Applique les migrations SQL manquantes (001_init.sql puis 002_extensions.sql)
     *        en s'appuyant sur PRAGMA user_version. Opération idempotente.
     * @return true si le schéma est à jour.
     */
    bool createSchema();

    /**
     * @brief Vide toutes les données utilisateur (F6) tout en préservant la table settings
     *        et la catégorie système « Non catégorisé ».
     * @return true si la réinitialisation atomique réussit.
     */
    bool resetAll();

    /**
     * @brief Charge le jeu de données fictives de démonstration (:/sql/demo_data.sql).
     * @return true si le script de démonstration s'exécute sans erreur.
     */
    bool loadDemoData();

    /**
     * @brief Renvoie la dernière erreur SQL ou d'entrée/sortie en français.
     * @return Message lisible, vide si la dernière opération a réussi.
     */
    QString lastError() const;

    /**
     * @brief Calcule l'emplacement standard du fichier cashflood.db dans AppDataLocation.
     * @return Chemin absolu vers la base locale de l'utilisateur.
     */
    static QString defaultDatabasePath();

private:
    bool executeSqlScript(const QString &resourcePath);
    int schemaVersion() const;
    bool setSchemaVersion(int version);

    QString m_connectionName;
    QString m_lastError;
    bool m_isOpen = false;
};

#endif // CASHFLOOD_DB_DATABASEMANAGER_H
