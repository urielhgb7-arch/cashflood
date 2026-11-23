/**
 * @file RecurringTableModel.h
 * @brief Modèle Qt tabulaire des règles de transactions récurrentes (B5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_QTMODELS_RECURRINGTABLEMODEL_H
#define CASHFLOOD_QTMODELS_RECURRINGTABLEMODEL_H

#include "models/RecurringTransaction.h"

#include <QAbstractTableModel>
#include <QHash>
#include <QList>
#include <QString>

class AppContext;

/**
 * @brief Affiche les échéances programmées (description, compte, catégorie, montant, fréquence, date, actif).
 */
class RecurringTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit RecurringTableModel(AppContext &context, QObject *parent = nullptr);

    RecurringTransaction recurringAt(int row) const;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

public slots:
    void refresh();

private:
    AppContext &m_context;
    QList<RecurringTransaction> m_items;
    QHash<int, QString> m_accountNames;
    QHash<int, QString> m_categoryNames;
};

#endif // CASHFLOOD_QTMODELS_RECURRINGTABLEMODEL_H
