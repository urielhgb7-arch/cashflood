/**
 * @file TransactionFilterProxyModel.cpp
 * @brief Implémentation du tri typé et du filtrage rapide des transactions (F5).
 * @author Groupe 08
 */

#include "qtmodels/TransactionFilterProxyModel.h"

#include "qtmodels/TransactionTableModel.h"

#include <QDate>

TransactionFilterProxyModel::TransactionFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setSortCaseSensitivity(Qt::CaseInsensitive);
}

void TransactionFilterProxyModel::setQuickText(const QString &text)
{
    m_quickText = text.trimmed();
    invalidateFilter();
}

QString TransactionFilterProxyModel::quickText() const
{
    return m_quickText;
}

bool TransactionFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (m_quickText.isEmpty() || sourceModel() == nullptr) {
        return true;
    }

    // Recherche rapide insensible à la casse sur l'ensemble des colonnes visibles
    const int cols = sourceModel()->columnCount(sourceParent);
    for (int col = 0; col < cols; ++col) {
        const QString text = sourceModel()->data(sourceModel()->index(sourceRow, col, sourceParent),
                                                 Qt::DisplayRole)
                                 .toString();
        if (text.contains(m_quickText, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

bool TransactionFilterProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    const QVariant lVal = sourceModel()->data(left, TransactionTableModel::SortRole);
    const QVariant rVal = sourceModel()->data(right, TransactionTableModel::SortRole);

    if (lVal.type() == QVariant::Date && rVal.type() == QVariant::Date) {
        return lVal.toDate() < rVal.toDate();
    }
    if (lVal.type() == QVariant::LongLong && rVal.type() == QVariant::LongLong) {
        return lVal.toLongLong() < rVal.toLongLong();
    }

    return QString::localeAwareCompare(lVal.toString(), rVal.toString()) < 0;
}
