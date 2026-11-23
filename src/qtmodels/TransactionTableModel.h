/**
 * @file TransactionTableModel.h
 * @brief Modèle Qt tabulaire affichant les transactions filtrées avec couleurs et pastilles (F1, F5, B4).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_QTMODELS_TRANSACTIONTABLEMODEL_H
#define CASHFLOOD_QTMODELS_TRANSACTIONTABLEMODEL_H

#include "models/Transaction.h"
#include "models/TransactionFilter.h"

#include <QAbstractTableModel>
#include <QHash>
#include <QList>
#include <QString>

class AppContext;

/**
 * @brief Adapte TransactionService pour QTableView (colonnes : date, description, catégorie, compte, étiquettes, montant).
 */
class TransactionTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column
    {
        DateColumn = 0,
        DescriptionColumn,
        CategoryColumn,
        AccountColumn,
        TagsColumn,
        AmountColumn,
        ColumnCount
    };

    static constexpr int SortRole = Qt::UserRole + 1;

    explicit TransactionTableModel(AppContext &context, QObject *parent = nullptr);

    void setFilter(const TransactionFilter &filter);
    TransactionFilter filter() const;
    Transaction transactionAt(int row) const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

public slots:
    void refresh();

private:
    AppContext &m_context;
    TransactionFilter m_filter;
    QList<Transaction> m_rows;
    QHash<int, QString> m_accountNames;
    QHash<int, QString> m_accountCurrencies;
    QHash<int, QString> m_categoryNames;
    QHash<int, QString> m_categoryColors;
    QHash<int, QString> m_tagNames;
};

#endif // CASHFLOOD_QTMODELS_TRANSACTIONTABLEMODEL_H
