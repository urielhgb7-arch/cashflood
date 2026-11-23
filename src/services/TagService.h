/**
 * @file TagService.h
 * @brief Logique métier des étiquettes colorées (B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_TAGSERVICE_H
#define CASHFLOOD_SERVICES_TAGSERVICE_H

#include "models/Tag.h"

#include <QList>
#include <QObject>
#include <QString>

class TagRepository;

/**
 * @brief Gère la création, modification, suppression et affectation des étiquettes aux transactions.
 */
class TagService : public QObject
{
    Q_OBJECT

public:
    explicit TagService(TagRepository &tagRepo, QObject *parent = nullptr);

    bool create(Tag &tag);
    bool update(const Tag &tag);
    bool remove(int id);
    QList<Tag> findAll() const;
    QList<Tag> findByTransaction(int transactionId) const;
    bool assign(int transactionId, const QList<int> &tagIds);
    QString lastError() const;

signals:
    void tagsChanged();

private:
    TagRepository &m_tagRepo;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_TAGSERVICE_H
