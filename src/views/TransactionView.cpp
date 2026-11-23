/**
 * @file TransactionView.cpp
 * @brief Implémentation de la vue des transactions (F1, F5).
 * @author Groupe 08
 */

#include "views/TransactionView.h"

#include "qtmodels/TransactionFilterProxyModel.h"
#include "qtmodels/TransactionTableModel.h"
#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/TransactionService.h"
#include "views/FilterBar.h"
#include "views/TransactionDialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

TransactionView::TransactionView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *toolbar = new QHBoxLayout();
    auto *addBtn = new QPushButton(QStringLiteral("+ Nouvelle transaction"), this);
    addBtn->setProperty("primary", true);
    auto *editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    deleteBtn->setProperty("danger", true);

    toolbar->addWidget(addBtn);
    toolbar->addWidget(editBtn);
    toolbar->addWidget(deleteBtn);
    toolbar->addStretch();

    m_filterBar = new FilterBar(m_context, this);

    m_model = new TransactionTableModel(m_context, this);
    m_proxy = new TransactionFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);

    m_table = new QTableView(this);
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setSortingEnabled(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(TransactionTableModel::DescriptionColumn, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addLayout(toolbar);
    layout->addWidget(m_filterBar);
    layout->addWidget(m_table, 1);

    connect(m_filterBar, &FilterBar::filterChanged, m_model, &TransactionTableModel::setFilter);
    connect(m_filterBar, &FilterBar::quickTextChanged, m_proxy, &TransactionFilterProxyModel::setQuickText);
    connect(addBtn, &QPushButton::clicked, this, &TransactionView::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &TransactionView::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &TransactionView::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &TransactionView::onEdit);
}

void TransactionView::onAdd()
{
    if (m_context.accounts().findAll().isEmpty()) {
        QMessageBox::information(this,
                                 QStringLiteral("Aucun compte"),
                                 QStringLiteral("Créez d'abord au moins un compte dans l'onglet Comptes."));
        return;
    }

    TransactionDialog dlg(m_context, Transaction(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Transaction tx = dlg.result();
    if (!m_context.transactions().add(tx)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.transactions().lastError());
    }
}

void TransactionView::onEdit()
{
    const int row = selectedSourceRow();
    if (row < 0) {
        return;
    }

    const Transaction current = m_model->transactionAt(row);
    TransactionDialog dlg(m_context, current, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_context.transactions().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.transactions().lastError());
    }
}

void TransactionView::onDelete()
{
    const int row = selectedSourceRow();
    if (row < 0) {
        return;
    }

    const Transaction current = m_model->transactionAt(row);
    const auto answer = QMessageBox::question(
        this,
        QStringLiteral("Supprimer la transaction"),
        QStringLiteral("Supprimer définitivement « %1 » ?").arg(current.description));
    if (answer != QMessageBox::Yes) {
        return;
    }

    if (!m_context.transactions().remove(current.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.transactions().lastError());
    }
}

int TransactionView::selectedSourceRow() const
{
    const QModelIndex proxyIndex = m_table->currentIndex();
    if (!proxyIndex.isValid()) {
        return -1;
    }
    return m_proxy->mapToSource(proxyIndex).row();
}
