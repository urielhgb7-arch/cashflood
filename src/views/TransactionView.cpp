/**
 * @file TransactionView.cpp
 * @brief Implémentation soignée de la vue des transactions (F1, F5).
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
#include "views/UiIcons.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

TransactionView::TransactionView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    // En-tête éditorial de page
    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Transactions"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(QStringLiteral("Recherchez, filtrez et gérez tous vos revenus et dépenses."), this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    m_editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    m_editBtn->setCursor(Qt::PointingHandCursor);
    m_editBtn->setToolTip(QStringLiteral("Selectionnez d'abord une transaction dans le tableau pour la modifier."));
    m_deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    m_deleteBtn->setProperty("danger", true);
    m_deleteBtn->setCursor(Qt::PointingHandCursor);
    m_deleteBtn->setToolTip(QStringLiteral("Selectionnez d'abord une transaction dans le tableau pour la supprimer."));
    auto *addBtn = new QPushButton(QStringLiteral("  Nouvelle transaction"), this);
    addBtn->setProperty("primary", true);
    addBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(Qt::white), 16));
    addBtn->setCursor(Qt::PointingHandCursor);
    addBtn->setToolTip(QStringLiteral("Ajouter un nouveau revenu ou une depense"));

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(m_editBtn);
    headerRow->addWidget(m_deleteBtn);
    headerRow->addWidget(addBtn);

    // Carte dédiée aux filtres multicritères
    auto *filterCard = new QFrame(this);
    filterCard->setProperty("card", true);
    auto *filterLayout = new QVBoxLayout(filterCard);
    filterLayout->setContentsMargins(14, 12, 14, 12);
    m_filterBar = new FilterBar(m_context, filterCard);
    filterLayout->addWidget(m_filterBar);

    m_model = new TransactionTableModel(m_context, this);
    m_proxy = new TransactionFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);

    m_table = new QTableView(this);
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setSortingEnabled(true);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->setCursor(Qt::PointingHandCursor);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(TransactionTableModel::DescriptionColumn, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addLayout(headerRow);
    layout->addWidget(filterCard);
    layout->addWidget(m_table, 1);

    connect(m_filterBar, &FilterBar::filterChanged, m_model, &TransactionTableModel::setFilter);
    connect(m_filterBar, &FilterBar::quickTextChanged, m_proxy, &TransactionFilterProxyModel::setQuickText);
    connect(addBtn, &QPushButton::clicked, this, &TransactionView::onAdd);
    connect(m_editBtn, &QPushButton::clicked, this, &TransactionView::onEdit);
    connect(m_deleteBtn, &QPushButton::clicked, this, &TransactionView::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &TransactionView::onEdit);

    auto syncSelection = [this]() {
        const bool hasSel = m_table->currentIndex().isValid();
        m_editBtn->setEnabled(hasSel);
        m_deleteBtn->setEnabled(hasSel);
    };
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged, this, syncSelection);
    connect(m_proxy, &QAbstractItemModel::modelReset, this, syncSelection);
    syncSelection();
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
        QStringLiteral("Supprimer définitivement '%1' ?").arg(current.description));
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
