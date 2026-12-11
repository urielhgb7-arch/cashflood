/**
 * @file QuoteTableModel.cpp
 * @brief Implémentation du modèle tabulaire des cotations boursières (B7).
 * @author Groupe 08
 */

#include "qtmodels/QuoteTableModel.h"

#include <QColor>
#include <algorithm>

QuoteTableModel::QuoteTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

void QuoteTableModel::setQuotes(const QList<StockQuote> &quotes,
                                bool newestFirst,
                                const QString &currency)
{
    beginResetModel();
    m_quotes = quotes;
    if (newestFirst && m_quotes.size() > 1) {
        std::reverse(m_quotes.begin(), m_quotes.end());
    }
    m_currency = currency.trimmed().toUpper();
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
    return parent.isValid() ? 0 : 4;
}

QVariant QuoteTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_quotes.size()) {
        return QVariant();
    }

    const StockQuote &q = m_quotes.at(index.row());
    const double base = (q.open > 0.0) ? q.open : q.close;
    const double pct = (base > 0.0) ? ((q.close - base) / base * 100.0) : 0.0;

    if (role == Qt::TextAlignmentRole && (index.column() == 2 || index.column() == 3)) {
        return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
    }
    if (role == Qt::ForegroundRole && index.column() == 3) {
        return (pct >= 0.0) ? QColor(QStringLiteral("#10B981")) : QColor(QStringLiteral("#EF4444"));
    }
    if (role != Qt::DisplayRole) {
        return QVariant();
    }

    const int decimals = (m_currency == QStringLiteral("XOF")) ? 0 : 2;
    switch (index.column()) {
    case 0:
        return q.symbol;
    case 1:
        return q.timestamp.isValid()
                   ? q.timestamp.toString(QStringLiteral("dd/MM/yyyy HH:mm"))
                   : q.date.toString(QStringLiteral("dd/MM/yyyy"));
    case 2:
        return QString::number(q.close, 'f', decimals);
    case 3:
        return QStringLiteral("%1%2 %")
            .arg(pct >= 0.0 ? QStringLiteral("+") : QString())
            .arg(QString::number(pct, 'f', 2));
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
        return QStringLiteral("Date / Séance");
    case 2:
        return m_currency.isEmpty()
                   ? QStringLiteral("Clôture")
                   : QStringLiteral("Clôture (%1)").arg(m_currency);
    case 3:
        return QStringLiteral("Variation");
    default:
        return QVariant();
    }
}
