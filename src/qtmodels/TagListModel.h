/**
 * @file TagListModel.h
 * @brief Modèle Qt de liste des étiquettes colorées (B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_QTMODELS_TAGLISTMODEL_H
#define CASHFLOOD_QTMODELS_TAGLISTMODEL_H

#include "models/Tag.h"

#include <QAbstractListModel>
#include <QList>

class AppContext;

/**
 * @brief Expose les étiquettes avec leur pastille de couleur et se rafraîchit automatiquement.
 */
class TagListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    explicit TagListModel(AppContext &context, QObject *parent = nullptr);

    Tag tagAt(int row) const;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

public slots:
    void refresh();

private:
    AppContext &m_context;
    QList<Tag> m_tags;
};

#endif // CASHFLOOD_QTMODELS_TAGLISTMODEL_H
