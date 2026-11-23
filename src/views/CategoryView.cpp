/**
 * @file CategoryView.cpp
 * @brief Implémentation de la vue des catégories (F3, B4).
 * @author Groupe 08
 */

#include "views/CategoryView.h"

#include "qtmodels/CategoryTableModel.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "views/CategoryDialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

CategoryView::CategoryView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *toolbar = new QHBoxLayout();
    auto *addBtn = new QPushButton(QStringLiteral("+ Nouvelle catégorie"), this);
    addBtn->setProperty("primary", true);
    auto *editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    deleteBtn->setProperty("danger", true);

    toolbar->addWidget(addBtn);
    toolbar->addWidget(editBtn);
    toolbar->addWidget(deleteBtn);
    toolbar->addStretch();

    m_model = new CategoryTableModel(m_context, this);
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addLayout(toolbar);
    layout->addWidget(m_table, 1);

    connect(addBtn, &QPushButton::clicked, this, &CategoryView::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &CategoryView::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &CategoryView::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &CategoryView::onEdit);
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
        QStringLiteral("Supprimer « %1 » ? Ses transactions seront déplacées vers « Non catégorisé ».")
            .arg(cat.name));
    if (reply != QMessageBox::Yes) {
        return;
    }

    if (!m_context.categories().remove(cat.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.categories().lastError());
    }
}
