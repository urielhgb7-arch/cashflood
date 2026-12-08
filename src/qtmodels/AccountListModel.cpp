/**
 * @file AccountListModel.cpp
 * @brief Implémentation du modèle de comptes avec support complet du drag-and-drop (F2).
 * @author Groupe 08
 */

#include "qtmodels/AccountListModel.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "utils/AppInfo.h"

#include <QColor>
#include <QDataStream>
#include <QMimeData>
#include <QPainter>
#include <QPixmap>

namespace {

const QString kAccountRowMimeType = QStringLiteral("application/x-cashflood-account-row");

QPixmap accountSwatch(const QString &hexColor)
{
    QPixmap pix(14, 14);
    pix.fill(Qt::transparent);
    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QColor c(hexColor.isEmpty() ? QStringLiteral("#2563EB") : hexColor);
    painter.setBrush(c.isValid() ? c : QColor(QStringLiteral("#2563EB")));
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(1, 1, 12, 12, 3, 3);
    return pix;
}

} // namespace

AccountListModel::AccountListModel(AppContext &context, QObject *parent)
    : QAbstractListModel(parent)
    , m_context(context)
{
    connect(&m_context.accounts(), &AccountService::accountsChanged,
            this, &AccountListModel::refresh);
    connect(&m_context, &AppContext::dataReset,
            this, &AccountListModel::refresh);
    refresh();
}

Account AccountListModel::accountAt(int row) const
{
    if (row < 0 || row >= m_accounts.size()) {
        return Account();
    }
    return m_accounts.at(row);
}

qint64 AccountListModel::balanceAt(int row) const
{
    if (row < 0 || row >= m_accounts.size()) {
        return 0;
    }
    return m_balances.value(m_accounts.at(row).id, 0);
}

int AccountListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_accounts.size();
}

QVariant AccountListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_accounts.size()) {
        return QVariant();
    }

    const Account &acc = m_accounts.at(index.row());
    if (role == Qt::DecorationRole) {
        return accountSwatch(acc.color);
    }
    if (role == Qt::DisplayRole) {
        const qint64 bal = m_balances.value(acc.id, 0);
        return QStringLiteral("%1 (%2)")
            .arg(acc.name, AppInfo::formatAmount(bal, acc.currency));
    }
    if (role == Qt::ToolTipRole) {
        const qint64 bal = m_balances.value(acc.id, 0);
        return QStringLiteral("%1 - Solde : %2. Cliquez pour selectionner ou glissez pour reordonner.")
            .arg(acc.name, AppInfo::formatAmount(bal, acc.currency));
    }
    return QVariant();
}

Qt::ItemFlags AccountListModel::flags(const QModelIndex &index) const
{
    const Qt::ItemFlags base = QAbstractListModel::flags(index);
    if (index.isValid()) {
        return base | Qt::ItemIsDragEnabled;
    }
    return base | Qt::ItemIsDropEnabled;
}

Qt::DropActions AccountListModel::supportedDropActions() const
{
    return Qt::MoveAction;
}

QStringList AccountListModel::mimeTypes() const
{
    return QStringList{kAccountRowMimeType};
}

QMimeData *AccountListModel::mimeData(const QModelIndexList &indexes) const
{
    QMimeData *mime = new QMimeData();
    QByteArray encoded;
    QDataStream stream(&encoded, QIODevice::WriteOnly);
    if (!indexes.isEmpty()) {
        stream << indexes.first().row();
    }
    mime->setData(kAccountRowMimeType, encoded);
    return mime;
}

bool AccountListModel::dropMimeData(const QMimeData *data,
                                    Qt::DropAction action,
                                    int row,
                                    int column,
                                    const QModelIndex &parent)
{
    Q_UNUSED(column)
    if (action == Qt::IgnoreAction || data == nullptr || !data->hasFormat(kAccountRowMimeType)) {
        return false;
    }

    QByteArray encoded = data->data(kAccountRowMimeType);
    QDataStream stream(&encoded, QIODevice::ReadOnly);
    int sourceRow = -1;
    stream >> sourceRow;

    int destRow = row;
    if (destRow < 0) {
        destRow = parent.isValid() ? parent.row() : m_accounts.size();
    }

    return moveRows(QModelIndex(), sourceRow, 1, QModelIndex(), destRow);
}

bool AccountListModel::moveRows(const QModelIndex &sourceParent,
                                int sourceRow,
                                int count,
                                const QModelIndex &destinationParent,
                                int destinationChild)
{
    if (sourceParent.isValid() || destinationParent.isValid() || count != 1) {
        return false;
    }
    if (sourceRow < 0 || sourceRow >= m_accounts.size()) {
        return false;
    }

    int targetIndex = destinationChild;
    if (targetIndex < 0) {
        targetIndex = 0;
    }
    if (targetIndex > m_accounts.size()) {
        targetIndex = m_accounts.size();
    }
    if (targetIndex == sourceRow || targetIndex == sourceRow + 1) {
        return false;
    }

    // Calcul du nouvel ordre avant persistance atomique via AccountService::reorder
    QList<Account> reordered = m_accounts;
    const Account moved = reordered.takeAt(sourceRow);
    const int insertPos = (targetIndex > sourceRow) ? (targetIndex - 1) : targetIndex;
    reordered.insert(insertPos, moved);

    QList<int> orderedIds;
    orderedIds.reserve(reordered.size());
    for (const Account &acc : reordered) {
        orderedIds.append(acc.id);
    }

    return m_context.accounts().reorder(orderedIds);
}

void AccountListModel::refresh()
{
    beginResetModel();
    m_accounts = m_context.accounts().findAll();
    m_balances.clear();
    for (const Account &acc : m_accounts) {
        m_balances.insert(acc.id, m_context.accounts().balanceOf(acc.id));
    }
    endResetModel();
}
