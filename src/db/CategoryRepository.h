/**
 * @file CategoryRepository.h
 * @brief Accès SQLite pour les catégories de transactions (F3, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_CATEGORYREPOSITORY_H
#define CASHFLOOD_DB_CATEGORYREPOSITORY_H

#include "models/Category.h"

#include <QList>
#include <QString>

class DatabaseManager;

/**
 * @brief Gère la table categories tout en protégeant la catégorie système « Non catégorisé ».
 */
class CategoryRepository
{
public:
    explicit CategoryRepository(DatabaseManager &dbManager);

    bool insert(Category &category);
    bool update(const Category &category);

    /**
     * @brief Supprime une catégorie après avoir réaffecté ses transactions et récurrences
     *        vers la catégorie par défaut dans la même transaction SQL.
     * @param id Identifiant de la catégorie à supprimer (refusé si c'est la catégorie par défaut).
     * @return true si la suppression réussit.
     */
    bool remove(int id);

    bool findById(int id, Category &out) const;
    QList<Category> findAll() const;
    int defaultCategoryId() const;
    QString lastError() const;

private:
    DatabaseManager &m_dbManager;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_DB_CATEGORYREPOSITORY_H
