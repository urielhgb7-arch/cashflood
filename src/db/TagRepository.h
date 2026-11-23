/**
 * @file TagRepository.h
 * @brief Accès SQLite pour les étiquettes et leur table de liaison transaction_tags (B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_DB_TAGREPOSITORY_H
#define CASHFLOOD_DB_TAGREPOSITORY_H

#include "models/Tag.h"

#include <QList>
#include <QString>

class DatabaseManager;

/**
 * @brief Gère le CRUD des étiquettes colorées et leur association N-N aux transactions.
 */
class TagRepository
{
public:
    explicit TagRepository(DatabaseManager &dbManager);

    bool insert(Tag &tag);
    bool update(const Tag &tag);
    bool remove(int id);
    QList<Tag> findAll() const;
    QList<Tag> findByTransaction(int transactionId) const;
    bool setForTransaction(int transactionId, const QList<int> &tagIds);
    QString lastError() const;

private:
    DatabaseManager &m_dbManager;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_DB_TAGREPOSITORY_H
