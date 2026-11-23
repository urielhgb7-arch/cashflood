/**
 * @file CategoryTableModel.h
 * @brief Modèle Qt tabulaire des catégories (F3, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_QTMODELS_CATEGORYTABLEMODEL_H
#define CASHFLOOD_QTMODELS_CATEGORYTABLEMODEL_H

#include "models/Category.h"

#include <QAbstractTableModel>
#include <QList>

class AppContext;

/**
 * @brief Affiche les catégories avec leur type, pastille couleur et nom d'icône.
 */
class CategoryTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit CategoryTableModel(AppContext &context, QObject *parent = nullptr);

    Category categoryAt(int row) const;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

public slots:
    void refresh();

private:
    AppContext &m_context;
    QList<Category> m_categories;
};

#endif // CASHFLOOD_QTMODELS_CATEGORYTABLEMODEL_H
