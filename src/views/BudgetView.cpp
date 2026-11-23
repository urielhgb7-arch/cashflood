/**
 * @file BudgetView.cpp
 * @brief Implémentation de la vue des budgets et jauges de consommation (F4).
 * @author Groupe 08
 */

#include "views/BudgetView.h"

#include "qtmodels/BudgetTableModel.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "utils/AppInfo.h"
#include "views/BudgetDialog.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <algorithm>

BudgetView::BudgetView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *toolbar = new QHBoxLayout();
    auto *addBtn = new QPushButton(QStringLiteral("+ Nouveau budget"), this);
    addBtn->setProperty("primary", true);
    auto *editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    deleteBtn->setProperty("danger", true);

    toolbar->addWidget(addBtn);
    toolbar->addWidget(editBtn);
    toolbar->addWidget(deleteBtn);
    toolbar->addStretch();

    m_model = new BudgetTableModel(m_context, this);
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_cardsLayout = new QVBoxLayout();
    m_cardsLayout->setSpacing(8);

    layout->addLayout(toolbar);
    layout->addLayout(m_cardsLayout);
    layout->addWidget(m_table, 1);

    connect(addBtn, &QPushButton::clicked, this, &BudgetView::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &BudgetView::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &BudgetView::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &BudgetView::onEdit);
    connect(m_model, &QAbstractItemModel::modelReset, this, &BudgetView::rebuildProgressCards);

    rebuildProgressCards();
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
                              QStringLiteral("Supprimer définitivement « %1 » ?").arg(b.name))
        != QMessageBox::Yes) {
        return;
    }

    if (!m_context.budgets().remove(b.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.budgets().lastError());
    }
}

void BudgetView::rebuildProgressCards()
{
    while (QLayoutItem *item = m_cardsLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    for (int row = 0; row < m_model->rowCount(); ++row) {
        const BudgetStatus st = m_model->statusAt(row);
        auto *card = new QFrame(this);
        card->setProperty("card", true);
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(12, 8, 12, 8);
        cardLayout->setSpacing(4);

        auto *header = new QLabel(
            QStringLiteral("<b>%1</b> — %2 / %3 (%4 %)")
                .arg(st.budget.name.toHtmlEscaped(),
                     AppInfo::formatAmount(st.spent),
                     AppInfo::formatAmount(st.budget.limitAmount),
                     QString::number(st.percentUsed * 100.0, 'f', 1)),
            card);

        auto *bar = new QProgressBar(card);
        bar->setRange(0, 100);
        bar->setValue(std::min(100, static_cast<int>(st.percentUsed * 100.0)));
        if (st.overLimit) {
            bar->setStyleSheet(QStringLiteral("QProgressBar::chunk { background-color: #DC2626; }"));
        } else if (st.percentUsed >= 0.8) {
            bar->setStyleSheet(QStringLiteral("QProgressBar::chunk { background-color: #D97706; }"));
        } else {
            bar->setStyleSheet(QStringLiteral("QProgressBar::chunk { background-color: #16A34A; }"));
        }

        cardLayout->addWidget(header);
        cardLayout->addWidget(bar);
        m_cardsLayout->addWidget(card);
    }
}
