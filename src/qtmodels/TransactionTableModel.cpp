/**
 * @file TransactionTableModel.cpp
 * @brief Implémentation du modèle tabulaire des transactions avec caches de libellés et pastilles couleur.
 * @author Groupe 08
 */

#include "qtmodels/TransactionTableModel.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/TagService.h"
#include "services/TransactionService.h"
#include "utils/AppInfo.h"

#include <QBrush>
#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QStringList>

namespace {

QPixmap colorSwatch(const QString &hexColor)
{
    QPixmap pix(12, 12);
    pix.fill(Qt::transparent);
    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QColor c(hexColor.isEmpty() ? QStringLiteral("#64748B") : hexColor);
    painter.setBrush(c.isValid() ? c : QColor(QStringLiteral("#64748B")));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(1, 1, 10, 10);
    return pix;
}

} // namespace

TransactionTableModel::TransactionTableModel(AppContext &context, QObject *parent)
    : QAbstractTableModel(parent)
    , m_context(context)
{
    connect(&m_context.transactions(), &TransactionService::transactionsChanged,
            this, &TransactionTableModel::refresh);
    connect(&m_context.accounts(), &AccountService::accountsChanged,
            this, &TransactionTableModel::refresh);
    connect(&m_context.categories(), &CategoryService::categoriesChanged,
            this, &TransactionTableModel::refresh);
    connect(&m_context.tags(), &TagService::tagsChanged,
            this, &TransactionTableModel::refresh);
    connect(&m_context, &AppContext::dataReset,
            this, &TransactionTableModel::refresh);

    refresh();
}

void TransactionTableModel::setFilter(const TransactionFilter &filter)
{
    m_filter = filter;
    refresh();
}

TransactionFilter TransactionTableModel::filter() const
{
    return m_filter;
}

Transaction TransactionTableModel::transactionAt(int row) const
{
    if (row < 0 || row >= m_rows.size()) {
        return Transaction();
    }
    return m_rows.at(row);
}

int TransactionTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

int TransactionTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant TransactionTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return QVariant();
    }

    const Transaction &tx = m_rows.at(index.row());

    if (role == SortRole) {
        switch (index.column()) {
        case DateColumn:
            return tx.date;
        case AmountColumn:
            return (tx.kind == TransactionKind::Income) ? tx.amount : -tx.amount;
        default:
            return data(index, Qt::DisplayRole);
        }
    }

    if (role == Qt::TextAlignmentRole && index.column() == AmountColumn) {
        return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
    }

    if (role == Qt::ForegroundRole && index.column() == AmountColumn) {
        if (tx.isTransfer) {
            return QBrush(QColor(QStringLiteral("#2563EB")));
        }
        return (tx.kind == TransactionKind::Income)
                   ? QBrush(QColor(QStringLiteral("#15803D")))
                   : QBrush(QColor(QStringLiteral("#DC2626")));
    }

    if (role == Qt::DecorationRole && index.column() == CategoryColumn) {
        return colorSwatch(tx.isTransfer ? QStringLiteral("#2563EB") : m_categoryColors.value(tx.categoryId));
    }

    if (role == Qt::ToolTipRole) {
        const QString currency = m_accountCurrencies.value(tx.accountId, QStringLiteral("XOF"));
        return QStringLiteral("%1 (%2) : %3\nCliquez pour selectionner, double-cliquez pour modifier.")
            .arg(tx.description.isEmpty() ? m_categoryNames.value(tx.categoryId) : tx.description,
                 m_accountNames.value(tx.accountId),
                 AppInfo::formatAmount(tx.amount, currency));
    }

    if (role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (index.column()) {
    case DateColumn:
        return tx.date.toString(QStringLiteral("dd/MM/yyyy"));
    case DescriptionColumn:
        return tx.description;
    case CategoryColumn:
        return tx.isTransfer
                   ? QStringLiteral("Virement")
                   : m_categoryNames.value(tx.categoryId, QStringLiteral("Non catégorisé"));
    case AccountColumn:
        return m_accountNames.value(tx.accountId);
    case TagsColumn: {
        QStringList names;
        for (int tagId : tx.tagIds) {
            const QString name = m_tagNames.value(tagId);
            if (!name.isEmpty()) {
                names.append(name);
            }
        }
        return names.join(QStringLiteral(", "));
    }
    case AmountColumn: {
        const QString currency = m_accountCurrencies.value(tx.accountId, QStringLiteral("XOF"));
        const qint64 signedAmount = (tx.kind == TransactionKind::Income) ? tx.amount : -tx.amount;
        const QString formatted = AppInfo::formatAmount(signedAmount, currency);
        return (tx.kind == TransactionKind::Income) ? (QStringLiteral("+") + formatted) : formatted;
    }
    default:
        return QVariant();
    }
}

QVariant TransactionTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
    case DateColumn:
        return QStringLiteral("Date");
    case DescriptionColumn:
        return QStringLiteral("Description");
    case CategoryColumn:
        return QStringLiteral("Catégorie");
    case AccountColumn:
        return QStringLiteral("Compte");
    case TagsColumn:
        return QStringLiteral("Étiquettes");
    case AmountColumn:
        return QStringLiteral("Montant");
    default:
        return QVariant();
    }
}

void TransactionTableModel::refresh()
{
    beginResetModel();

    m_accountNames.clear();
    m_accountCurrencies.clear();
    for (const Account &acc : m_context.accounts().findAll()) {
        m_accountNames.insert(acc.id, acc.name);
        m_accountCurrencies.insert(acc.id, acc.currency);
    }

    m_categoryNames.clear();
    m_categoryColors.clear();
    for (const Category &cat : m_context.categories().findAll()) {
        m_categoryNames.insert(cat.id, cat.name);
        m_categoryColors.insert(cat.id, cat.color);
    }

    m_tagNames.clear();
    for (const Tag &tag : m_context.tags().findAll()) {
        m_tagNames.insert(tag.id, tag.name);
    }

    m_rows = m_context.transactions().search(m_filter);
    endResetModel();
}
