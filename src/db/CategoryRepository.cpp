/**
 * @file CategoryRepository.cpp
 * @brief Implémentation des requêtes préparées SQLite pour la table categories.
 * @author Groupe 08
 */

#include "db/CategoryRepository.h"

#include "db/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

Category categoryFromQuery(const QSqlQuery &query)
{
    Category category;
    category.id = query.value(0).toInt();
    category.name = query.value(1).toString();
    category.kind = categoryKindFromString(query.value(2).toString());
    category.color = query.value(3).toString();
    category.icon = query.value(4).toString();
    return category;
}

} // namespace

CategoryRepository::CategoryRepository(DatabaseManager &dbManager)
    : m_dbManager(dbManager)
{
}

bool CategoryRepository::insert(Category &category)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "INSERT INTO categories (name, kind, color, icon) "
        "VALUES (:name, :kind, :color, :icon)"));
    query.bindValue(QStringLiteral(":name"), category.name);
    query.bindValue(QStringLiteral(":kind"), toString(category.kind));
    query.bindValue(QStringLiteral(":color"), category.color);
    query.bindValue(QStringLiteral(":icon"), category.icon);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible d'insérer la catégorie : %1")
                          .arg(query.lastError().text());
        return false;
    }

    category.id = query.lastInsertId().toInt();
    return true;
}

bool CategoryRepository::update(const Category &category)
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "UPDATE categories SET name = :name, kind = :kind, color = :color, icon = :icon "
        "WHERE id = :id"));
    query.bindValue(QStringLiteral(":name"), category.name);
    query.bindValue(QStringLiteral(":kind"), toString(category.kind));
    query.bindValue(QStringLiteral(":color"), category.color);
    query.bindValue(QStringLiteral(":icon"), category.icon);
    query.bindValue(QStringLiteral(":id"), category.id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Impossible de modifier la catégorie : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Catégorie introuvable (id %1).").arg(category.id);
        return false;
    }

    return true;
}

bool CategoryRepository::remove(int id)
{
    m_lastError.clear();
    const int defId = defaultCategoryId();
    if (id == defId) {
        m_lastError = QStringLiteral("La catégorie par défaut « Non catégorisé » ne peut pas être supprimée.");
        return false;
    }

    QSqlDatabase db = m_dbManager.database();
    if (!db.transaction()) {
        m_lastError = QStringLiteral("Impossible de démarrer la transaction de suppression de catégorie.");
        return false;
    }

    // Réaffectation des transactions vers « Non catégorisé » avant suppression (contrainte RESTRICT)
    QSqlQuery reassignTx(db);
    reassignTx.prepare(QStringLiteral(
        "UPDATE transactions SET category_id = :defaultId WHERE category_id = :id"));
    reassignTx.bindValue(QStringLiteral(":defaultId"), defId);
    reassignTx.bindValue(QStringLiteral(":id"), id);
    if (!reassignTx.exec()) {
        m_lastError = QStringLiteral("Impossible de réaffecter les transactions : %1")
                          .arg(reassignTx.lastError().text());
        db.rollback();
        return false;
    }

    // Réaffectation des récurrences qui référencent aussi cette catégorie
    QSqlQuery reassignRec(db);
    reassignRec.prepare(QStringLiteral(
        "UPDATE recurring_transactions SET category_id = :defaultId WHERE category_id = :id"));
    reassignRec.bindValue(QStringLiteral(":defaultId"), defId);
    reassignRec.bindValue(QStringLiteral(":id"), id);
    if (!reassignRec.exec()) {
        m_lastError = QStringLiteral("Impossible de réaffecter les récurrences : %1")
                          .arg(reassignRec.lastError().text());
        db.rollback();
        return false;
    }

    QSqlQuery delQuery(db);
    delQuery.prepare(QStringLiteral("DELETE FROM categories WHERE id = :id"));
    delQuery.bindValue(QStringLiteral(":id"), id);
    if (!delQuery.exec()) {
        m_lastError = QStringLiteral("Impossible de supprimer la catégorie : %1")
                          .arg(delQuery.lastError().text());
        db.rollback();
        return false;
    }

    if (delQuery.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("Catégorie introuvable (id %1).").arg(id);
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_lastError = QStringLiteral("Impossible de valider la suppression de la catégorie : %1")
                          .arg(db.lastError().text());
        db.rollback();
        return false;
    }

    return true;
}

bool CategoryRepository::findById(int id, Category &out) const
{
    m_lastError.clear();
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, name, kind, color, icon FROM categories WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture de la catégorie : %1")
                          .arg(query.lastError().text());
        return false;
    }

    if (!query.next()) {
        m_lastError = QStringLiteral("Catégorie introuvable (id %1).").arg(id);
        return false;
    }

    out = categoryFromQuery(query);
    return true;
}

QList<Category> CategoryRepository::findAll() const
{
    m_lastError.clear();
    QList<Category> result;
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral(
        "SELECT id, name, kind, color, icon FROM categories ORDER BY id ASC"));

    if (!query.exec()) {
        m_lastError = QStringLiteral("Erreur de lecture des catégories : %1")
                          .arg(query.lastError().text());
        return result;
    }

    while (query.next()) {
        result.append(categoryFromQuery(query));
    }
    return result;
}

int CategoryRepository::defaultCategoryId() const
{
    QSqlQuery query(m_dbManager.database());
    query.prepare(QStringLiteral("SELECT id FROM categories WHERE name = :name LIMIT 1"));
    query.bindValue(QStringLiteral(":name"), QStringLiteral("Non catégorisé"));
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 1;
}

QString CategoryRepository::lastError() const
{
    return m_lastError;
}
