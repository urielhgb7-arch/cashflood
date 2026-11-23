/**
 * @file AccountListModel.h
 * @brief Modèle Qt de liste des comptes avec solde calculé et glisser-déposer persistant (F2).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_QTMODELS_ACCOUNTLISTMODEL_H
#define CASHFLOOD_QTMODELS_ACCOUNTLISTMODEL_H

#include "models/Account.h"

#include <QAbstractListModel>
#include <QHash>
#include <QList>

class AppContext;

/**
 * @brief Expose les comptes ordonnés et répercute tout réordonnancement vers AccountService::reorder.
 */
class AccountListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    explicit AccountListModel(AppContext &context, QObject *parent = nullptr);

    Account accountAt(int row) const;
    qint64 balanceAt(int row) const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    Qt::DropActions supportedDropActions() const override;
    QStringList mimeTypes() const override;
    QMimeData *mimeData(const QModelIndexList &indexes) const override;
    bool dropMimeData(const QMimeData *data,
                      Qt::DropAction action,
                      int row,
                      int column,
                      const QModelIndex &parent) override;
    bool moveRows(const QModelIndex &sourceParent,
                  int sourceRow,
                  int count,
                  const QModelIndex &destinationParent,
                  int destinationChild) override;

public slots:
    void refresh();

private:
    AppContext &m_context;
    QList<Account> m_accounts;
    QHash<int, qint64> m_balances;
};

#endif // CASHFLOOD_QTMODELS_ACCOUNTLISTMODEL_H
