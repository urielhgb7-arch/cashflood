/**
 * @file TagRepository.cpp
 * @brief Implémentation des requêtes préparées SQLite pour tags et transaction_tags.
 * @author Groupe 08
 */

#include "db/TagRepository.h"

#include "db/DatabaseManager.h"

#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

Tag tagFromQuery(const QSqlQuery &query)
{
    Tag tag;
    tag.id = query.value(0).toInt();
    tag.name = query.value(1).toString();
    tag.color = query.value(2).toString();
    return tag;
}

} // namespace

TagRepository::TagRepository(DatabaseManager &dbManager)
    : m_dbManager(dbManager)
{
}

bool TagRepository::insert(Tag &tag)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("INSERT INTO tags (name, color) VALUES (:name, :color)"));
    query.bindValue(QStringLiteral(":name"), tag.name);
    query.bindValue(QStringLiteral(":color"), tag.color);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible d'insérer l'étiquette : %1")
                          .arg(query.lastError().text());
        return false;
    }

    tag.id = query.lastInsertId().toInt();
    return true;
}

bool TagRepository::update(const Tag &tag)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("UPDATE tags SET name = :name, color = :color WHERE id = :id"));
    query.bindValue(QStringLiteral(":name"), tag.name);
    query.bindValue(QStringLiteral(":color"), tag.color);
    query.bindValue(QStringLiteral(":id"), tag.id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de modifier l'étiquette : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Étiquette introuvable (id %1).").arg(tag.id);
        return false;
    }

    return true;
}

bool TagRepository::remove(int id)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("DELETE FROM tags WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de supprimer l'étiquette : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Étiquette introuvable (id %1).").arg(id);
        return false;
    }

    return true;
}

QList<Tag> TagRepository::findAll() const
{
    m_lastError.clear();
    QList<Tag> result;
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("SELECT id, name, color FROM tags ORDER BY name ASC, id ASC"));

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture des étiquettes : %1")
                          .arg(query.lastError().text());
        return result;
    }

    while (query.next()) {
        result.append(tagFromQuery(query));
    }
    return result;
}

QList<Tag> TagRepository::findByTransaction(int transactionId) const
{
    m_lastError.clear();
    QList<Tag> result;
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT t.id, t.name, t.color "
        "FROM tags t "
        "INNER JOIN transaction_tags tt ON tt.tag_id = t.id "
        "WHERE tt.transaction_id = :txId "
        "ORDER BY t.name ASC, t.id ASC"));
    query.bindValue(QStringLiteral(":txId"), transactionId);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture des étiquettes de la transaction : %1")
                          .arg(query.lastError().text());
        return result;
    }

    while (query.next()) {
        result.append(tagFromQuery(query));
    }
    return result;
}

bool TagRepository::setForTransaction(int transactionId, const QList<int> &tagIds)
{
    m_lastError.clear();
    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction d'assignation d'étiquettes.");
        return false;
    }

    QSqlQuery clearQuery(db);
    clearQuery.prepare(QStringLiteral("DELETE FROM transaction_tags WHERE transaction_id = :txId"));
    clearQuery.bindValue(QStringLiteral(":txId"), transactionId);
    if (!clearQuery.exec()) {
        m_lastError = QStringLiteral("Impossible de réinitialiser les étiquettes : %1")
                          .arg(clearQuery.lastError().text());
        db.rollback();
        return false;
    }

    // Déduplication explicite des identifiants pour respecter la clé primaire composite
    QSet<int> uniqueIds;
    QSqlQuery insertQuery(db);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO transaction_tags (transaction_id, tag_id) VALUES (:txId, :tagId)"));

    for (int tagId : tagIds) {
        if (tagId <= 0 || uniqueIds.contains(tagId)) {
            continue;
        }
        uniqueIds.insert(tagId);
        insertQuery.bindValue(QStringLiteral(":txId"), transactionId);
        insertQuery.bindValue(QStringLiteral(":tagId"), tagId);
        if (!insertQuery.exec()) {
            m_lastError = QStringLiteral("Impossible d'associer l'étiquette : %1")
                              .arg(insertQuery.lastError().text());
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider les étiquettes : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    return true;
}

QString TagRepository::lastError() const
{
    return m_lastError;
}
