/**
 * @file CategoryService.cpp
 * @brief Implémentation de la logique métier des catégories (F3, B4).
 * @author Groupe 08
 */

#include "services/CategoryService.h"

#include "db/CategoryRepository.h"

CategoryService::CategoryService(CategoryRepository &categoryRepo, QObject *parent)
    : QObject(parent)
    , m_categoryRepo(categoryRepo)
{
}

bool CategoryService::create(Category &category)
{
    m_lastError.clear();
    category.name = category.name.trimmed();
    if (category.name.isEmpty()) {
        m_lastError = QStringLiteral("Le nom de la catégorie ne peut pas être vide.");
        return false;
    }

    if (category.color.trimmed().isEmpty()) {
        category.color = QStringLiteral("#64748B");
    }

    if (!m_categoryRepo.insert(category)) {
        m_lastError = m_categoryRepo.lastError();
        return false;
    }

    emit categoriesChanged();
    return true;
}

bool CategoryService::update(const Category &category)
{
    m_lastError.clear();
    if (category.id <= 0) {
        m_lastError = QStringLiteral("Identifiant de catégorie invalide.");
        return false;
    }

    Category sanitized = category;
    sanitized.name = sanitized.name.trimmed();
    if (sanitized.name.isEmpty()) {
        m_lastError = QStringLiteral("Le nom de la catégorie ne peut pas être vide.");
        return false;
    }

    if (!m_categoryRepo.update(sanitized)) {
        m_lastError = m_categoryRepo.lastError();
        return false;
    }

    emit categoriesChanged();
    return true;
}

bool CategoryService::remove(int id)
{
    m_lastError.clear();
    if (!m_categoryRepo.remove(id)) {
        m_lastError = m_categoryRepo.lastError();
        return false;
    }

    emit categoriesChanged();
    return true;
}

QList<Category> CategoryService::findAll() const
{
    return m_categoryRepo.findAll();
}

bool CategoryService::findById(int id, Category &out) const
{
    if (!m_categoryRepo.findById(id, out)) {
        m_lastError = m_categoryRepo.lastError();
        return false;
    }
    return true;
}

int CategoryService::defaultCategoryId() const
{
    return m_categoryRepo.defaultCategoryId();
}

QString CategoryService::lastError() const
{
    return m_lastError;
}
