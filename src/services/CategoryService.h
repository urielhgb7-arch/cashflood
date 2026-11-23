/**
 * @file CategoryService.h
 * @brief Logique métier des catégories de revenus et dépenses (F3, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_CATEGORYSERVICE_H
#define CASHFLOOD_SERVICES_CATEGORYSERVICE_H

#include "models/Category.h"

#include <QList>
#include <QObject>
#include <QString>

class CategoryRepository;

/**
 * @brief Valide les opérations CRUD sur les catégories et notifie l'interface via categoriesChanged().
 */
class CategoryService : public QObject
{
    Q_OBJECT

public:
    explicit CategoryService(CategoryRepository &categoryRepo, QObject *parent = nullptr);

    bool create(Category &category);
    bool update(const Category &category);
    bool remove(int id);
    QList<Category> findAll() const;
    bool findById(int id, Category &out) const;
    int defaultCategoryId() const;
    QString lastError() const;

signals:
    void categoriesChanged();

private:
    CategoryRepository &m_categoryRepo;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_CATEGORYSERVICE_H
