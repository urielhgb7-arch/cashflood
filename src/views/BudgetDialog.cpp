/**
 * @file BudgetDialog.cpp
 * @brief Implémentation du dialogue de budget (F4).
 * @author Groupe 08
 */

#include "views/BudgetDialog.h"

#include "services/AppContext.h"
#include "services/CategoryService.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QVBoxLayout>

BudgetDialog::BudgetDialog(AppContext &context, const Budget &budget, QWidget *parent)
    : QDialog(parent)
    , m_initial(budget)
{
    setWindowTitle(budget.id > 0 ? QStringLiteral("Modifier le budget")
                                 : QStringLiteral("Nouveau budget"));
    setMinimumWidth(400);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_nameEdit = new QLineEdit(budget.name, this);

    m_limitSpin = new QSpinBox(this);
    m_limitSpin->setRange(1, 1000000000);
    m_limitSpin->setSingleStep(5000);
    m_limitSpin->setSuffix(QStringLiteral(" XOF"));
    m_limitSpin->setValue(budget.limitAmount > 0 ? static_cast<int>(budget.limitAmount) : 50000);

    m_periodCombo = new QComboBox(this);
    m_periodCombo->addItem(QStringLiteral("Hebdomadaire"), static_cast<int>(BudgetPeriod::Weekly));
    m_periodCombo->addItem(QStringLiteral("Mensuel"), static_cast<int>(BudgetPeriod::Monthly));
    m_periodCombo->addItem(QStringLiteral("Annuel"), static_cast<int>(BudgetPeriod::Yearly));
    const int idx = m_periodCombo->findData(static_cast<int>(budget.period));
    if (idx >= 0) {
        m_periodCombo->setCurrentIndex(idx);
    }

    const QDate defaultStart(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    m_startDateEdit = new QDateEdit(budget.startDate.isValid() ? budget.startDate : defaultStart, this);
    m_startDateEdit->setCalendarPopup(true);
    m_startDateEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_activeCheck = new QCheckBox(QStringLiteral("Budget actif"), this);
    m_activeCheck->setChecked(budget.active);

    m_categoriesList = new QListWidget(this);
    m_categoriesList->setMaximumHeight(140);
    for (const Category &cat : context.categories().findAll()) {
        if (cat.kind == CategoryKind::Income) {
            continue;
        }
        auto *item = new QListWidgetItem(cat.name, m_categoriesList);
        item->setData(Qt::UserRole, cat.id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(budget.categoryIds.contains(cat.id) ? Qt::Checked : Qt::Unchecked);
    }

    form->addRow(QStringLiteral("Intitulé :"), m_nameEdit);
    form->addRow(QStringLiteral("Plafond :"), m_limitSpin);
    form->addRow(QStringLiteral("Période :"), m_periodCombo);
    form->addRow(QStringLiteral("Date de début :"), m_startDateEdit);
    form->addRow(QStringLiteral("Suivi :"), m_activeCheck);
    form->addRow(QStringLiteral("Catégories :"), m_categoriesList);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addLayout(form);
    layout->addWidget(buttons);
}

Budget BudgetDialog::result() const
{
    Budget b = m_initial;
    b.name = m_nameEdit->text().trimmed();
    b.limitAmount = m_limitSpin->value();
    b.period = static_cast<BudgetPeriod>(m_periodCombo->currentData().toInt());
    b.startDate = m_startDateEdit->date();
    b.active = m_activeCheck->isChecked();

    b.categoryIds.clear();
    for (int i = 0; i < m_categoriesList->count(); ++i) {
        const QListWidgetItem *item = m_categoriesList->item(i);
        if (item->checkState() == Qt::Checked) {
            b.categoryIds.append(item->data(Qt::UserRole).toInt());
        }
    }
    return b;
}
