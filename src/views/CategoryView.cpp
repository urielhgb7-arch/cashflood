/**
 * @file CategoryView.cpp
 * @brief Implémentation soignée de la vue des catégories (F3, B4).
 * @author Groupe 08
 */

#include "views/CategoryView.h"

#include "qtmodels/CategoryTableModel.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "views/CategoryDialog.h"
#include "views/UiIcons.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

CategoryView::CategoryView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Catégories"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(QStringLiteral("Organisez vos flux avec des catégories colorées (revenus, dépenses ou mixtes)."), this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    auto *editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    editBtn->setCursor(Qt::PointingHandCursor);
    editBtn->setToolTip(QStringLiteral("Modifier la categorie selectionnee"));
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    deleteBtn->setProperty("danger", true);
    deleteBtn->setCursor(Qt::PointingHandCursor);
    deleteBtn->setToolTip(QStringLiteral("Supprimer la categorie selectionnee"));
    auto *addBtn = new QPushButton(QStringLiteral("  Nouvelle catégorie"), this);
    addBtn->setProperty("primary", true);
    addBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(Qt::white), 16));
    addBtn->setCursor(Qt::PointingHandCursor);
    addBtn->setToolTip(QStringLiteral("Creer une nouvelle categorie"));

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(editBtn);
    headerRow->addWidget(deleteBtn);
    headerRow->addWidget(addBtn);

    m_model = new CategoryTableModel(m_context, this);
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->setCursor(Qt::PointingHandCursor);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addLayout(headerRow);
    layout->addWidget(m_table, 1);

    connect(addBtn, &QPushButton::clicked, this, &CategoryView::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &CategoryView::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &CategoryView::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &CategoryView::onEdit);

    auto syncSelection = [this, editBtn, deleteBtn]() {
        const bool hasSel = m_table->currentIndex().isValid();
        editBtn->setEnabled(hasSel);
        deleteBtn->setEnabled(hasSel);
    };
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged, this, syncSelection);
    connect(m_model, &QAbstractItemModel::modelReset, this, syncSelection);
    syncSelection();
}

void CategoryView::onAdd()
{
    CategoryDialog dlg(Category(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Category cat = dlg.result();
    if (!m_context.categories().create(cat)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.categories().lastError());
    }
}

void CategoryView::onEdit()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    CategoryDialog dlg(m_model->categoryAt(idx.row()), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_context.categories().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.categories().lastError());
    }
}

void CategoryView::onDelete()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    const Category cat = m_model->categoryAt(idx.row());
    const auto reply = QMessageBox::question(
        this,
        QStringLiteral("Supprimer la catégorie"),
        QStringLiteral("Supprimer '%1' ? Ses transactions seront déplacées vers 'Non catégorisé'.")
            .arg(cat.name));
    if (reply != QMessageBox::Yes) {
        return;
    }

    if (!m_context.categories().remove(cat.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.categories().lastError());
    }
}
