/**
 * @file BudgetTableModel.cpp
 * @brief Implémentation du modèle tabulaire des budgets et alertes de plafond (F4).
 * @author Groupe 08
 */

#include "qtmodels/BudgetTableModel.h"

#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "utils/AppInfo.h"

#include <QBrush>
#include <QColor>

namespace {

QString periodLabel(BudgetPeriod period)
{
    switch (period) {
    case BudgetPeriod::Weekly:
        return QStringLiteral("Hebdomadaire");
    case BudgetPeriod::Monthly:
        return QStringLiteral("Mensuel");
    case BudgetPeriod::Yearly:
        return QStringLiteral("Annuel");
    }
    return QStringLiteral("Mensuel");
}

} // namespace

BudgetTableModel::BudgetTableModel(AppContext &context, QObject *parent)
    : QAbstractTableModel(parent)
    , m_context(context)
{
    connect(&m_context.budgets(), &BudgetService::budgetsChanged,
            this, &BudgetTableModel::refresh);
    connect(&m_context, &AppContext::dataReset,
            this, &BudgetTableModel::refresh);
    refresh();
}

void BudgetTableModel::setReferenceDate(const QDate &date)
{
    m_refDate = date.isValid() ? date : QDate::currentDate();
    refresh();
}

Budget BudgetTableModel::budgetAt(int row) const
{
    if (row < 0 || row >= m_statuses.size()) {
        return Budget();
    }
    return m_statuses.at(row).budget;
}

BudgetStatus BudgetTableModel::statusAt(int row) const
{
    if (row < 0 || row >= m_statuses.size()) {
        return BudgetStatus();
    }
    return m_statuses.at(row);
}

int BudgetTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_statuses.size();
}

int BudgetTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : 6;
}

QVariant BudgetTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_statuses.size()) {
        return QVariant();
    }

    const BudgetStatus &st = m_statuses.at(index.row());

    if (role == Qt::TextAlignmentRole && (index.column() == 2 || index.column() == 3 || index.column() == 4)) {
        return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
    }

    if (role == Qt::ForegroundRole && (index.column() == 4 || index.column() == 5)) {
        if (st.overLimit) {
            return QBrush(QColor(QStringLiteral("#DC2626")));
        }
        if (st.percentUsed >= 0.8) {
            return QBrush(QColor(QStringLiteral("#D97706")));
        }
        return QBrush(QColor(QStringLiteral("#15803D")));
    }

    if (role == Qt::ToolTipRole) {
        return QStringLiteral("Budget %1 : %2 / %3 (%4%). Cliquez pour selectionner, double-cliquez pour modifier.")
            .arg(st.budget.name,
                 AppInfo::formatAmount(st.spent),
                 AppInfo::formatAmount(st.budget.limitAmount),
                 QString::number(st.percentUsed * 100.0, 'f', 0));
    }

    if (role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (index.column()) {
    case 0:
        return st.budget.name;
    case 1:
        return periodLabel(st.budget.period);
    case 2:
        return AppInfo::formatAmount(st.spent);
    case 3:
        return AppInfo::formatAmount(st.budget.limitAmount);
    case 4:
        return QStringLiteral("%1 %").arg(QString::number(st.percentUsed * 100.0, 'f', 1));
    case 5:
        if (!st.budget.active) {
            return QStringLiteral("Inactif");
        }
        if (st.overLimit) {
            return QStringLiteral("Dépassé");
        }
        if (st.percentUsed >= 0.8) {
            return QStringLiteral("Alerte");
        }
        return QStringLiteral("OK");
    default:
        return QVariant();
    }
}

QVariant BudgetTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
    case 0:
        return QStringLiteral("Budget");
    case 1:
        return QStringLiteral("Période");
    case 2:
        return QStringLiteral("Dépensé");
    case 3:
        return QStringLiteral("Plafond");
    case 4:
        return QStringLiteral("Utilisation");
    case 5:
        return QStringLiteral("État");
    default:
        return QVariant();
    }
}

void BudgetTableModel::refresh()
{
    beginResetModel();
    m_statuses = m_context.budgets().allStatuses(m_refDate);
    endResetModel();
}
