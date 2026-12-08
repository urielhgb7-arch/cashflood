/**
 * @file RecurringTableModel.cpp
 * @brief Implémentation du modèle tabulaire des transactions récurrentes (B5).
 * @author Groupe 08
 */

#include "qtmodels/RecurringTableModel.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/RecurrenceService.h"
#include "utils/AppInfo.h"

#include <QBrush>
#include <QColor>

namespace {

QString frequencyLabel(RecurrenceFrequency freq)
{
    switch (freq) {
    case RecurrenceFrequency::Daily:
        return QStringLiteral("Quotidienne");
    case RecurrenceFrequency::Weekly:
        return QStringLiteral("Hebdomadaire");
    case RecurrenceFrequency::Monthly:
        return QStringLiteral("Mensuelle");
    case RecurrenceFrequency::Yearly:
        return QStringLiteral("Annuelle");
    }
    return QStringLiteral("Mensuelle");
}

} // namespace

RecurringTableModel::RecurringTableModel(AppContext &context, QObject *parent)
    : QAbstractTableModel(parent)
    , m_context(context)
{
    connect(&m_context.recurrences(), &RecurrenceService::recurringChanged,
            this, &RecurringTableModel::refresh);
    connect(&m_context.accounts(), &AccountService::accountsChanged,
            this, &RecurringTableModel::refresh);
    connect(&m_context.categories(), &CategoryService::categoriesChanged,
            this, &RecurringTableModel::refresh);
    connect(&m_context, &AppContext::dataReset,
            this, &RecurringTableModel::refresh);
    refresh();
}

RecurringTransaction RecurringTableModel::recurringAt(int row) const
{
    if (row < 0 || row >= m_items.size()) {
        return RecurringTransaction();
    }
    return m_items.at(row);
}

int RecurringTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

int RecurringTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : 7;
}

QVariant RecurringTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return QVariant();
    }

    const RecurringTransaction &rec = m_items.at(index.row());

    if (role == Qt::TextAlignmentRole && index.column() == 3) {
        return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
    }

    if (role == Qt::ForegroundRole && index.column() == 3) {
        return (rec.kind == TransactionKind::Income)
                   ? QBrush(QColor(QStringLiteral("#15803D")))
                   : QBrush(QColor(QStringLiteral("#DC2626")));
    }

    if (role == Qt::ToolTipRole) {
        return QStringLiteral("%1 (%2, %3). Cliquez pour selectionner, double-cliquez pour modifier.")
            .arg(rec.description,
                 frequencyLabel(rec.frequency),
                 AppInfo::formatAmount(rec.amount));
    }

    if (role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (index.column()) {
    case 0:
        return rec.description;
    case 1:
        return m_accountNames.value(rec.accountId);
    case 2:
        return m_categoryNames.value(rec.categoryId);
    case 3: {
        const qint64 signedAmount = (rec.kind == TransactionKind::Income) ? rec.amount : -rec.amount;
        return AppInfo::formatAmount(signedAmount);
    }
    case 4:
        return frequencyLabel(rec.frequency);
    case 5:
        return rec.nextDue.toString(QStringLiteral("dd/MM/yyyy"));
    case 6:
        return rec.active ? QStringLiteral("Oui") : QStringLiteral("Non");
    default:
        return QVariant();
    }
}

QVariant RecurringTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
    case 0:
        return QStringLiteral("Description");
    case 1:
        return QStringLiteral("Compte");
    case 2:
        return QStringLiteral("Catégorie");
    case 3:
        return QStringLiteral("Montant");
    case 4:
        return QStringLiteral("Fréquence");
    case 5:
        return QStringLiteral("Prochaine échéance");
    case 6:
        return QStringLiteral("Active");
    default:
        return QVariant();
    }
}

void RecurringTableModel::refresh()
{
    beginResetModel();

    m_accountNames.clear();
    for (const Account &acc : m_context.accounts().findAll()) {
        m_accountNames.insert(acc.id, acc.name);
    }
    m_categoryNames.clear();
    for (const Category &cat : m_context.categories().findAll()) {
        m_categoryNames.insert(cat.id, cat.name);
    }

    m_items = m_context.recurrences().findAll();
    endResetModel();
}
