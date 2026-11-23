/**
 * @file TransactionDialog.cpp
 * @brief Implémentation du dialogue de saisie de transaction (F1, B4).
 * @author Groupe 08
 */

#include "views/TransactionDialog.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"
#include "services/TagService.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QVBoxLayout>

TransactionDialog::TransactionDialog(AppContext &context,
                                     const Transaction &transaction,
                                     QWidget *parent)
    : QDialog(parent)
    , m_context(context)
    , m_initial(transaction)
{
    setWindowTitle(transaction.id > 0 ? QStringLiteral("Modifier la transaction")
                                      : QStringLiteral("Nouvelle transaction"));
    setMinimumWidth(420);

    auto *mainLayout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_accountCombo = new QComboBox(this);
    for (const Account &acc : m_context.accounts().findAll()) {
        m_accountCombo->addItem(acc.name, acc.id);
    }
    if (m_initial.accountId > 0) {
        const int idx = m_accountCombo->findData(m_initial.accountId);
        if (idx >= 0) {
            m_accountCombo->setCurrentIndex(idx);
        }
    }

    m_kindCombo = new QComboBox(this);
    m_kindCombo->addItem(QStringLiteral("Dépense"), static_cast<int>(TransactionKind::Expense));
    m_kindCombo->addItem(QStringLiteral("Revenu"), static_cast<int>(TransactionKind::Income));
    m_kindCombo->setCurrentIndex(m_initial.kind == TransactionKind::Income ? 1 : 0);

    m_categoryCombo = new QComboBox(this);

    m_amountSpin = new QSpinBox(this);
    m_amountSpin->setRange(0, 1000000000);
    m_amountSpin->setSingleStep(500);
    m_amountSpin->setSuffix(QStringLiteral(" XOF"));
    m_amountSpin->setValue(static_cast<int>(m_initial.amount));

    m_dateEdit = new QDateEdit(m_initial.date.isValid() ? m_initial.date : QDate::currentDate(), this);
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_descriptionEdit = new QLineEdit(m_initial.description, this);
    m_descriptionEdit->setPlaceholderText(QStringLiteral("Ex. Courses, loyer, salaire..."));

    m_tagsList = new QListWidget(this);
    m_tagsList->setMaximumHeight(110);
    for (const Tag &tag : m_context.tags().findAll()) {
        auto *item = new QListWidgetItem(tag.name, m_tagsList);
        item->setData(Qt::UserRole, tag.id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(m_initial.tagIds.contains(tag.id) ? Qt::Checked : Qt::Unchecked);
    }

    form->addRow(QStringLiteral("Compte :"), m_accountCombo);
    form->addRow(QStringLiteral("Type :"), m_kindCombo);
    form->addRow(QStringLiteral("Catégorie :"), m_categoryCombo);
    form->addRow(QStringLiteral("Montant :"), m_amountSpin);
    form->addRow(QStringLiteral("Date :"), m_dateEdit);
    form->addRow(QStringLiteral("Description :"), m_descriptionEdit);
    form->addRow(QStringLiteral("Étiquettes :"), m_tagsList);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    mainLayout->addLayout(form);
    mainLayout->addWidget(buttons);

    connect(m_kindCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &TransactionDialog::populateCategoriesForKind);

    populateCategoriesForKind();
    if (m_initial.categoryId > 0) {
        const int idx = m_categoryCombo->findData(m_initial.categoryId);
        if (idx >= 0) {
            m_categoryCombo->setCurrentIndex(idx);
        }
    }
}

Transaction TransactionDialog::result() const
{
    Transaction tx = m_initial;
    tx.accountId = m_accountCombo->currentData().toInt();
    tx.categoryId = m_categoryCombo->currentData().toInt();
    tx.kind = static_cast<TransactionKind>(m_kindCombo->currentData().toInt());
    tx.amount = m_amountSpin->value();
    tx.date = m_dateEdit->date();
    tx.description = m_descriptionEdit->text().trimmed();

    tx.tagIds.clear();
    for (int i = 0; i < m_tagsList->count(); ++i) {
        const QListWidgetItem *item = m_tagsList->item(i);
        if (item->checkState() == Qt::Checked) {
            tx.tagIds.append(item->data(Qt::UserRole).toInt());
        }
    }
    return tx;
}

void TransactionDialog::populateCategoriesForKind()
{
    const int previousId = m_categoryCombo->currentData().toInt();
    const auto selectedKind = static_cast<TransactionKind>(m_kindCombo->currentData().toInt());

    m_categoryCombo->clear();
    for (const Category &cat : m_context.categories().findAll()) {
        // Ne propose que les catégories compatibles avec le sens choisi (Income/Expense/Both)
        const bool compatible =
            (cat.kind == CategoryKind::Both)
            || (selectedKind == TransactionKind::Income && cat.kind == CategoryKind::Income)
            || (selectedKind == TransactionKind::Expense && cat.kind == CategoryKind::Expense);
        if (compatible) {
            m_categoryCombo->addItem(cat.name, cat.id);
        }
    }

    const int idx = m_categoryCombo->findData(previousId);
    if (idx >= 0) {
        m_categoryCombo->setCurrentIndex(idx);
    }
}
