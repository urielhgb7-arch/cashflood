/**
 * @file QuoteTableModel.cpp
 * @brief Implémentation du modèle tabulaire des cotations boursières (B7).
 * @author Groupe 08
 */

#include "qtmodels/QuoteTableModel.h"

QuoteTableModel::QuoteTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

void QuoteTableModel::setQuotes(const QList<StockQuote> &quotes)
{
    beginResetModel();
    m_quotes = quotes;
    endResetModel();
}

StockQuote QuoteTableModel::quoteAt(int row) const
{
    if (row < 0 || row >= m_quotes.size()) {
        return StockQuote();
    }
    return m_quotes.at(row);
}

int QuoteTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_quotes.size();
}

int QuoteTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : 3;
}

QVariant QuoteTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_quotes.size()) {
        return QVariant();
    }

    const StockQuote &q = m_quotes.at(index.row());
    if (role == Qt::TextAlignmentRole && index.column() == 2) {
        return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
    }
    if (role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (index.column()) {
    case 0:
        return q.symbol;
    case 1:
        return q.timestamp.isValid()
                   ? q.timestamp.toString(QStringLiteral("dd/MM/yyyy HH:mm"))
                   : q.date.toString(QStringLiteral("dd/MM/yyyy"));
    case 2:
        return QString::number(q.close, 'f', 2);
    default:
        return QVariant();
    }
}

QVariant QuoteTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
    case 0:
        return QStringLiteral("Symbole");
    case 1:
        return QStringLiteral("Date");
    case 2:
        return QStringLiteral("Clôture");
    default:
        return QVariant();
    }
}
