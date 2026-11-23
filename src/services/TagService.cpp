/**
 * @file TagService.cpp
 * @brief Implémentation de la logique métier des étiquettes colorées (B4).
 * @author Groupe 08
 */

#include "services/TagService.h"

#include "db/TagRepository.h"

TagService::TagService(TagRepository &tagRepo, QObject *parent)
    : QObject(parent)
    , m_tagRepo(tagRepo)
{
}

bool TagService::create(Tag &tag)
{
    m_lastError.clear();
    tag.name = tag.name.trimmed();
    if (tag.name.isEmpty()) {
        m_lastError = QStringLiteral("Le nom de l'étiquette ne peut pas être vide.");
        return false;
    }
    if (tag.color.trimmed().isEmpty()) {
        tag.color = QStringLiteral("#3B82F6");
    }

    if (!m_tagRepo.insert(tag)) {
        m_lastError = m_tagRepo.lastError();
        return false;
    }

    emit tagsChanged();
    return true;
}

bool TagService::update(const Tag &tag)
{
    m_lastError.clear();
    if (tag.id <= 0) {
        m_lastError = QStringLiteral("Identifiant d'étiquette invalide.");
        return false;
    }

    Tag sanitized = tag;
    sanitized.name = sanitized.name.trimmed();
    if (sanitized.name.isEmpty()) {
        m_lastError = QStringLiteral("Le nom de l'étiquette ne peut pas être vide.");
        return false;
    }

    if (!m_tagRepo.update(sanitized)) {
        m_lastError = m_tagRepo.lastError();
        return false;
    }

    emit tagsChanged();
    return true;
}

bool TagService::remove(int id)
{
    m_lastError.clear();
    if (!m_tagRepo.remove(id)) {
        m_lastError = m_tagRepo.lastError();
        return false;
    }

    emit tagsChanged();
    return true;
}

QList<Tag> TagService::findAll() const
{
    return m_tagRepo.findAll();
}

QList<Tag> TagService::findByTransaction(int transactionId) const
{
    return m_tagRepo.findByTransaction(transactionId);
}

bool TagService::assign(int transactionId, const QList<int> &tagIds)
{
    m_lastError.clear();
    if (transactionId <= 0) {
        m_lastError = QStringLiteral("Identifiant de transaction invalide.");
        return false;
    }

    if (!m_tagRepo.setForTransaction(transactionId, tagIds)) {
        m_lastError = m_tagRepo.lastError();
        return false;
    }

    emit tagsChanged();
    return true;
}

QString TagService::lastError() const
{
    return m_lastError;
}
