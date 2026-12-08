/**
 * @file CategoryTableModel.cpp
 * @brief Implémentation du modèle tabulaire des catégories (F3, B4).
 * @author Groupe 08
 */

#include "qtmodels/CategoryTableModel.h"

#include "services/AppContext.h"
#include "services/CategoryService.h"

#include <QColor>
#include <QPainter>
#include <QPixmap>

namespace {

QString kindLabel(CategoryKind kind)
{
    switch (kind) {
    case CategoryKind::Income:
        return QStringLiteral("Revenu");
    case CategoryKind::Expense:
        return QStringLiteral("Dépense");
    case CategoryKind::Both:
        return QStringLiteral("Mixte");
    }
    return QStringLiteral("Mixte");
}

QPixmap swatch(const QString &hex)
{
    QPixmap pix(12, 12);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor c(hex.isEmpty() ? QStringLiteral("#64748B") : hex);
    p.setBrush(c.isValid() ? c : QColor(QStringLiteral("#64748B")));
    p.setPen(Qt::NoPen);
    p.drawEllipse(1, 1, 10, 10);
    return pix;
}

} // namespace

CategoryTableModel::CategoryTableModel(AppContext &context, QObject *parent)
    : QAbstractTableModel(parent)
    , m_context(context)
{
    connect(&m_context.categories(), &CategoryService::categoriesChanged,
            this, &CategoryTableModel::refresh);
    connect(&m_context, &AppContext::dataReset,
            this, &CategoryTableModel::refresh);
    refresh();
}

Category CategoryTableModel::categoryAt(int row) const
{
    if (row < 0 || row >= m_categories.size()) {
        return Category();
    }
    return m_categories.at(row);
}

int CategoryTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_categories.size();
}

int CategoryTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : 4;
}

QVariant CategoryTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_categories.size()) {
        return QVariant();
    }

    const Category &cat = m_categories.at(index.row());
    if (role == Qt::DecorationRole && index.column() == 0) {
        return swatch(cat.color);
    }
    if (role == Qt::ToolTipRole) {
        return QStringLiteral("Categorie %1 (%2). Cliquez pour selectionner ou modifier.")
            .arg(cat.name, kindLabel(cat.kind));
    }
    if (role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (index.column()) {
    case 0:
        return cat.name;
    case 1:
        return kindLabel(cat.kind);
    case 2:
        return cat.color;
    case 3:
        return cat.icon;
    default:
        return QVariant();
    }
}

QVariant CategoryTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
    case 0:
        return QStringLiteral("Nom");
    case 1:
        return QStringLiteral("Type");
    case 2:
        return QStringLiteral("Couleur");
    case 3:
        return QStringLiteral("Icône");
    default:
        return QVariant();
    }
}

void CategoryTableModel::refresh()
{
    beginResetModel();
    m_categories = m_context.categories().findAll();
    endResetModel();
}
