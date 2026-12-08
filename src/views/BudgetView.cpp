/**
 * @file BudgetView.cpp
 * @brief Implémentation épurée de la vue des budgets avec jauge peinte directement dans la table (F4).
 * @author Groupe 08
 */

#include "views/BudgetView.h"

#include "qtmodels/BudgetTableModel.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/SettingsService.h"
#include "views/BudgetDialog.h"
#include "views/UiIcons.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>
#include <algorithm>

namespace {

/**
 * @brief Peint une barre de progression compacte et lisible dans la colonne 'Utilisation'.
 */
class BudgetProgressDelegate : public QStyledItemDelegate
{
public:
    BudgetProgressDelegate(const BudgetTableModel &model,
                           const SettingsService &settings,
                           QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
        , m_model(model)
        , m_settings(settings)
    {
    }

    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        if (index.column() != 4) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (option.state & QStyle::State_Selected) {
            painter->fillRect(option.rect, option.palette.highlight());
        }

        const BudgetStatus st = m_model.statusAt(index.row());
        const bool dark = (m_settings.themeMode() == ThemeMode::Dark);
        const qreal ratio = std::min(1.0, std::max(0.0, st.percentUsed));

        const QRectF track(option.rect.left() + 10,
                           option.rect.center().y() - 4,
                           option.rect.width() - 68,
                           8);

        painter->setPen(Qt::NoPen);
        painter->setBrush(dark ? QColor(QStringLiteral("#1E293B")) : QColor(QStringLiteral("#E4E4E7")));
        painter->drawRoundedRect(track, 4, 4);

        const QColor fillCol = st.overLimit
                                   ? QColor(QStringLiteral("#EF4444"))
                                   : (st.percentUsed >= 0.8 ? QColor(QStringLiteral("#F59E0B"))
                                                            : QColor(QStringLiteral("#10B981")));
        if (ratio > 0.0) {
            QRectF fill = track;
            fill.setWidth(qMax(6.0, track.width() * ratio));
            painter->setBrush(fillCol);
            painter->drawRoundedRect(fill, 4, 4);
        }

        painter->setPen(dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B")));
        const QRectF textRect(track.right() + 6, option.rect.top(), 46, option.rect.height());
        painter->drawText(textRect,
                          Qt::AlignRight | Qt::AlignVCenter,
                          QStringLiteral("%1 %").arg(QString::number(st.percentUsed * 100.0, 'f', 0)));

        painter->restore();
    }

private:
    const BudgetTableModel &m_model;
    const SettingsService &m_settings;
};

} // namespace

BudgetView::BudgetView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Budgets"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(QStringLiteral("Plafonds par catégorie et suivi de consommation."), this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    m_editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    m_editBtn->setCursor(Qt::PointingHandCursor);
    m_editBtn->setToolTip(QStringLiteral("Modifier le budget selectionne"));
    m_deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    m_deleteBtn->setProperty("danger", true);
    m_deleteBtn->setCursor(Qt::PointingHandCursor);
    m_deleteBtn->setToolTip(QStringLiteral("Supprimer le budget selectionne"));
    auto *addBtn = new QPushButton(QStringLiteral("  Nouveau budget"), this);
    addBtn->setProperty("primary", true);
    addBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(Qt::white), 16));
    addBtn->setCursor(Qt::PointingHandCursor);

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(m_editBtn);
    headerRow->addWidget(m_deleteBtn);
    headerRow->addWidget(addBtn);

    m_model = new BudgetTableModel(m_context, this);
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setItemDelegate(new BudgetProgressDelegate(*m_model, m_context.settings(), m_table));
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->setCursor(Qt::PointingHandCursor);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(42);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setColumnWidth(4, 175);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addLayout(headerRow);
    layout->addWidget(m_table, 1);

    connect(addBtn, &QPushButton::clicked, this, &BudgetView::onAdd);
    connect(m_editBtn, &QPushButton::clicked, this, &BudgetView::onEdit);
    connect(m_deleteBtn, &QPushButton::clicked, this, &BudgetView::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &BudgetView::onEdit);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &BudgetView::updateActionButtons);
    connect(m_model, &QAbstractItemModel::modelReset,
            this, &BudgetView::updateActionButtons);
    connect(&m_context.settings(), &SettingsService::themeModeChanged,
            this, [this]() { m_table->viewport()->update(); });

    updateActionButtons();
}

void BudgetView::onAdd()
{
    BudgetDialog dlg(m_context, Budget(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Budget b = dlg.result();
    if (!m_context.budgets().create(b)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.budgets().lastError());
    }
}

void BudgetView::onEdit()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    BudgetDialog dlg(m_context, m_model->budgetAt(idx.row()), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_context.budgets().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.budgets().lastError());
    }
}

void BudgetView::onDelete()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    const Budget b = m_model->budgetAt(idx.row());
    if (QMessageBox::question(this,
                              QStringLiteral("Supprimer le budget"),
                              QStringLiteral("Supprimer définitivement '%1' ?").arg(b.name))
        != QMessageBox::Yes) {
        return;
    }

    if (!m_context.budgets().remove(b.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.budgets().lastError());
    }
}

void BudgetView::updateActionButtons()
{
    const bool hasSelection = m_table->currentIndex().isValid();
    m_editBtn->setEnabled(hasSelection);
    m_deleteBtn->setEnabled(hasSelection);
}
