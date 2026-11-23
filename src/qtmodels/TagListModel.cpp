/**
 * @file TagListModel.cpp
 * @brief Implémentation du modèle de liste des étiquettes colorées (B4).
 * @author Groupe 08
 */

#include "qtmodels/TagListModel.h"

#include "services/AppContext.h"
#include "services/TagService.h"

#include <QColor>
#include <QPainter>
#include <QPixmap>

namespace {

QPixmap tagSwatch(const QString &hex)
{
    QPixmap pix(12, 12);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor c(hex.isEmpty() ? QStringLiteral("#3B82F6") : hex);
    p.setBrush(c.isValid() ? c : QColor(QStringLiteral("#3B82F6")));
    p.setPen(Qt::NoPen);
    p.drawEllipse(1, 1, 10, 10);
    return pix;
}

} // namespace

TagListModel::TagListModel(AppContext &context, QObject *parent)
    : QAbstractListModel(parent)
    , m_context(context)
{
    connect(&m_context.tags(), &TagService::tagsChanged,
            this, &TagListModel::refresh);
    connect(&m_context, &AppContext::dataReset,
            this, &TagListModel::refresh);
    refresh();
}

Tag TagListModel::tagAt(int row) const
{
    if (row < 0 || row >= m_tags.size()) {
        return Tag();
    }
    return m_tags.at(row);
}

int TagListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_tags.size();
}

QVariant TagListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tags.size()) {
        return QVariant();
    }

    const Tag &tag = m_tags.at(index.row());
    if (role == Qt::DecorationRole) {
        return tagSwatch(tag.color);
    }
    if (role == Qt::DisplayRole) {
        return tag.name;
    }
    return QVariant();
}

void TagListModel::refresh()
{
    beginResetModel();
    m_tags = m_context.tags().findAll();
    endResetModel();
}
