/**
 * @file TransactionFilterProxyModel.h
 * @brief Proxy Qt de tri typé par colonne et de recherche instantanée sur les transactions (F5).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_QTMODELS_TRANSACTIONFILTERPROXYMODEL_H
#define CASHFLOOD_QTMODELS_TRANSACTIONFILTERPROXYMODEL_H

#include <QSortFilterProxyModel>
#include <QString>

/**
 * @brief Enveloppe TransactionTableModel pour trier dates/montants proprement et filtrer à la frappe.
 */
class TransactionFilterProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit TransactionFilterProxyModel(QObject *parent = nullptr);

    void setQuickText(const QString &text);
    QString quickText() const;

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    QString m_quickText;
};

#endif // CASHFLOOD_QTMODELS_TRANSACTIONFILTERPROXYMODEL_H
