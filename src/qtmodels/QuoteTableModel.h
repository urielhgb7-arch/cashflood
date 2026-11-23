/**
 * @file QuoteTableModel.h
 * @brief Modèle Qt tabulaire des cotations boursières (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_QTMODELS_QUOTETABLEMODEL_H
#define CASHFLOOD_QTMODELS_QUOTETABLEMODEL_H

#include "models/StockQuote.h"

#include <QAbstractTableModel>
#include <QList>

/**
 * @brief Présente l'historique de cours (symbole, date, clôture) dans StockView.
 */
class QuoteTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit QuoteTableModel(QObject *parent = nullptr);

    void setQuotes(const QList<StockQuote> &quotes);
    StockQuote quoteAt(int row) const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    QList<StockQuote> m_quotes;
};

#endif // CASHFLOOD_QTMODELS_QUOTETABLEMODEL_H
