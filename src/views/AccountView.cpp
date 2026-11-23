/**
 * @file AccountView.cpp
 * @brief Implémentation de la vue des comptes avec drag-and-drop (F2).
 * @author Groupe 08
 */

#include "views/AccountView.h"

#include "qtmodels/AccountListModel.h"
#include "services/AccountService.h"
#include "services/AppContext.h"
#include "utils/AppInfo.h"
#include "views/AccountDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

AccountView::AccountView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *toolbar = new QHBoxLayout();
    auto *addBtn = new QPushButton(QStringLiteral("+ Nouveau compte"), this);
    addBtn->setProperty("primary", true);
    auto *editBtn = new QPushButton(QStringLiteral("Modifier"), this);
    auto *deleteBtn = new QPushButton(QStringLiteral("Supprimer"), this);
    deleteBtn->setProperty("danger", true);

    m_totalLabel = new QLabel(this);
    m_totalLabel->setStyleSheet(QStringLiteral("font-weight: 600; font-size: 14px;"));

    toolbar->addWidget(addBtn);
    toolbar->addWidget(editBtn);
    toolbar->addWidget(deleteBtn);
    toolbar->addStretch();
    toolbar->addWidget(m_totalLabel);

    auto *hint = new QLabel(QStringLiteral("Astuce : glissez-déposez un compte dans la liste pour changer son ordre."), this);
    hint->setStyleSheet(QStringLiteral("color: #64748B;"));

    m_model = new AccountListModel(m_context, this);
    m_listView = new QListView(this);
    m_listView->setModel(m_model);
    m_listView->setDragEnabled(true);
    m_listView->setAcceptDrops(true);
    m_listView->setDropIndicatorShown(true);
    m_listView->setDragDropMode(QAbstractItemView::InternalMove);
    m_listView->setSpacing(4);

    layout->addLayout(toolbar);
    layout->addWidget(hint);
    layout->addWidget(m_listView, 1);

    connect(addBtn, &QPushButton::clicked, this, &AccountView::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &AccountView::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &AccountView::onDelete);
    connect(m_listView, &QListView::doubleClicked, this, &AccountView::onEdit);
    connect(&m_context.accounts(), &AccountService::accountsChanged, this, &AccountView::updateTotalLabel);
    connect(&m_context, &AppContext::dataReset, this, &AccountView::updateTotalLabel);

    updateTotalLabel();
}

void AccountView::onAdd()
{
    AccountDialog dlg(Account(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Account acc = dlg.result();
    if (!m_context.accounts().create(acc)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.accounts().lastError());
    }
}

void AccountView::onEdit()
{
    const QModelIndex idx = m_listView->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    AccountDialog dlg(m_model->accountAt(idx.row()), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    if (!m_context.accounts().update(dlg.result())) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.accounts().lastError());
    }
}

void AccountView::onDelete()
{
    const QModelIndex idx = m_listView->currentIndex();
    if (!idx.isValid()) {
        return;
    }

    const Account acc = m_model->accountAt(idx.row());
    // Tentative de suppression sûre d'abord ; si des transactions existent, propose suppression complète
    if (m_context.accounts().remove(acc.id, false)) {
        return;
    }

    const auto reply = QMessageBox::question(
        this,
        QStringLiteral("Supprimer le compte"),
        QStringLiteral("%1\n\nVoulez-vous supprimer le compte « %2 » ainsi que toutes ses transactions ?")
            .arg(m_context.accounts().lastError(), acc.name));
    if (reply != QMessageBox::Yes) {
        return;
    }

    if (!m_context.accounts().remove(acc.id, true)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.accounts().lastError());
    }
}

void AccountView::updateTotalLabel()
{
    m_totalLabel->setText(QStringLiteral("Solde total : %1")
                              .arg(AppInfo::formatAmount(m_context.accounts().totalBalance())));
}
