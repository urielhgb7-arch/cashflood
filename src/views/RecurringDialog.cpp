/**
 * @file RecurringDialog.cpp
 * @brief Implémentation du dialogue de transaction récurrente (B5).
 * @author Groupe 08
 */

#include "views/RecurringDialog.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/CategoryService.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>

RecurringDialog::RecurringDialog(AppContext &context,
                                 const RecurringTransaction &recurring,
                                 QWidget *parent)
    : QDialog(parent)
    , m_initial(recurring)
{
    setWindowTitle(recurring.id > 0 ? QStringLiteral("Modifier l'échéance récurrente")
                                    : QStringLiteral("Nouvelle échéance récurrente"));
    setMinimumWidth(400);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_accountCombo = new QComboBox(this);
    for (const Account &acc : context.accounts().findAll()) {
        m_accountCombo->addItem(acc.name, acc.id);
    }
    if (recurring.accountId > 0) {
        const int idx = m_accountCombo->findData(recurring.accountId);
        if (idx >= 0) {
            m_accountCombo->setCurrentIndex(idx);
        }
    }

    m_kindCombo = new QComboBox(this);
    m_kindCombo->addItem(QStringLiteral("Dépense"), static_cast<int>(TransactionKind::Expense));
    m_kindCombo->addItem(QStringLiteral("Revenu"), static_cast<int>(TransactionKind::Income));
    m_kindCombo->setCurrentIndex(recurring.kind == TransactionKind::Income ? 1 : 0);

    m_categoryCombo = new QComboBox(this);
    for (const Category &cat : context.categories().findAll()) {
        m_categoryCombo->addItem(cat.name, cat.id);
    }
    if (recurring.categoryId > 0) {
        const int idx = m_categoryCombo->findData(recurring.categoryId);
        if (idx >= 0) {
            m_categoryCombo->setCurrentIndex(idx);
        }
    }

    m_amountSpin = new QSpinBox(this);
    m_amountSpin->setRange(0, 1000000000);
    m_amountSpin->setSingleStep(1000);
    m_amountSpin->setSuffix(QStringLiteral(" XOF"));
    m_amountSpin->setValue(static_cast<int>(recurring.amount));

    m_descriptionEdit = new QLineEdit(recurring.description, this);

    m_frequencyCombo = new QComboBox(this);
    m_frequencyCombo->addItem(QStringLiteral("Quotidienne"), static_cast<int>(RecurrenceFrequency::Daily));
    m_frequencyCombo->addItem(QStringLiteral("Hebdomadaire"), static_cast<int>(RecurrenceFrequency::Weekly));
    m_frequencyCombo->addItem(QStringLiteral("Mensuelle"), static_cast<int>(RecurrenceFrequency::Monthly));
    m_frequencyCombo->addItem(QStringLiteral("Annuelle"), static_cast<int>(RecurrenceFrequency::Yearly));
    const int fIdx = m_frequencyCombo->findData(static_cast<int>(recurring.frequency));
    if (fIdx >= 0) {
        m_frequencyCombo->setCurrentIndex(fIdx);
    }

    m_nextDueEdit = new QDateEdit(recurring.nextDue.isValid() ? recurring.nextDue : QDate::currentDate(), this);
    m_nextDueEdit->setCalendarPopup(true);
    m_nextDueEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_hasEndDateCheck = new QCheckBox(QStringLiteral("Définir une date de fin"), this);
    m_hasEndDateCheck->setChecked(recurring.endDate.isValid());

    m_endDateEdit = new QDateEdit(recurring.endDate.isValid() ? recurring.endDate : QDate::currentDate().addYears(1), this);
    m_endDateEdit->setCalendarPopup(true);
    m_endDateEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_endDateEdit->setEnabled(recurring.endDate.isValid());
    connect(m_hasEndDateCheck, &QCheckBox::toggled, m_endDateEdit, &QDateEdit::setEnabled);

    m_activeCheck = new QCheckBox(QStringLiteral("Active"), this);
    m_activeCheck->setChecked(recurring.active);

    form->addRow(QStringLiteral("Compte :"), m_accountCombo);
    form->addRow(QStringLiteral("Type :"), m_kindCombo);
    form->addRow(QStringLiteral("Catégorie :"), m_categoryCombo);
    form->addRow(QStringLiteral("Montant :"), m_amountSpin);
    form->addRow(QStringLiteral("Description :"), m_descriptionEdit);
    form->addRow(QStringLiteral("Fréquence :"), m_frequencyCombo);
    form->addRow(QStringLiteral("Prochaine échéance :"), m_nextDueEdit);
    form->addRow(m_hasEndDateCheck, m_endDateEdit);
    form->addRow(QStringLiteral("Statut :"), m_activeCheck);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addLayout(form);
    layout->addWidget(buttons);
}

RecurringTransaction RecurringDialog::result() const
{
    RecurringTransaction rec = m_initial;
    rec.accountId = m_accountCombo->currentData().toInt();
    rec.categoryId = m_categoryCombo->currentData().toInt();
    rec.kind = static_cast<TransactionKind>(m_kindCombo->currentData().toInt());
    rec.amount = m_amountSpin->value();
    rec.description = m_descriptionEdit->text().trimmed();
    rec.frequency = static_cast<RecurrenceFrequency>(m_frequencyCombo->currentData().toInt());
    rec.nextDue = m_nextDueEdit->date();
    rec.endDate = m_hasEndDateCheck->isChecked() ? m_endDateEdit->date() : QDate();
    rec.active = m_activeCheck->isChecked();
    return rec;
}
