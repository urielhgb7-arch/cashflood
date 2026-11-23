/**
 * @file RecurringView.cpp
 * @brief Implémentation de la vue des transactions récurrentes (B5).
 * @author Groupe 08
 */

#include "views/RecurringView.h"

#include "qtmodels/RecurringTableModel.h"
#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/RecurrenceService.h"
#include "views/RecurringDialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

RecurringView::RecurringView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *toolbar = new QHBoxLayout();
    auto *addBtn = new QPushButton(QStringLiteral("+ Nouvelle récurrence"), this);
    addBtn->setProperty("primary", true);
    auto *editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    deleteBtn->setProperty("danger", true);
    auto *generateBtn = new QPushButton(QStringLiteral("Générer les échéances dues"), this);

    toolbar->addWidget(addBtn);
    toolbar->addWidget(editBtn);
    toolbar->addWidget(deleteBtn);
    toolbar->addStretch();
    toolbar->addWidget(generateBtn);

    m_model = new RecurringTableModel(m_context, this);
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

    connect(addBtn, &QPushButton::clicked, this, &RecurringView::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &RecurringView::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &RecurringView::onDelete);
    connect(generateBtn, &QPushButton::clicked, this, &RecurringView::onGenerateDue);
    connect(m_table, &QTableView::doubleClicked, this, &RecurringView::onEdit);
}

void RecurringView::onAdd()
{
    if (m_context.accounts().findAll().isEmpty()) {
        QMessageBox::information(this,
                                 QStringLiteral("Aucun compte"),
                                 QStringLiteral("Créez d'abord au moins un compte."));
        return;
    }

    RecurringDialog dlg(m_context, RecurringTransaction(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    RecurringTransaction rec = dlg.result();
    if (!m_context.recurrences().create(rec)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.recurrences().lastError());
    }
}

void RecurringView::onEdit()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    RecurringDialog dlg(m_context, m_model->recurringAt(idx.row()), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_context.recurrences().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.recurrences().lastError());
    }
}

void RecurringView::onDelete()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    const RecurringTransaction rec = m_model->recurringAt(idx.row());
    if (QMessageBox::question(this,
                              QStringLiteral("Supprimer la récurrence"),
                              QStringLiteral("Supprimer « %1 » ? Les transactions déjà générées seront conservées.")
                                  .arg(rec.description))
        != QMessageBox::Yes) {
        return;
    }

    if (!m_context.recurrences().remove(rec.id)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.recurrences().lastError());
    }
}

void RecurringView::onGenerateDue()
{
    const int count = m_context.recurrences().generateDue(QDate::currentDate());
    QMessageBox::information(this,
                             QStringLiteral("Échéances générées"),
                             QStringLiteral("%1 transaction(s) récurrente(s) créée(s).").arg(count));
}
