/**
 * @file ChartsView.cpp
 * @brief Implémentation de la vue des graphiques analytiques (B2).
 * @author Groupe 08
 */

#include "views/ChartsView.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/StatisticsService.h"
#include "services/TransactionService.h"
#include "views/BalanceLineChart.h"
#include "views/BudgetBarChart.h"
#include "views/CategoryPieChart.h"

#include <QComboBox>
#include <QDateEdit>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

ChartsView::ChartsView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *controls = new QHBoxLayout();
    m_fromEdit = new QDateEdit(QDate::currentDate().addMonths(-5), this);
    m_fromEdit->setCalendarPopup(true);
    m_fromEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_toEdit = new QDateEdit(QDate::currentDate(), this);
    m_toEdit->setCalendarPopup(true);
    m_toEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_accountCombo = new QComboBox(this);

    controls->addWidget(new QLabel(QStringLiteral("Du :"), this));
    controls->addWidget(m_fromEdit);
    controls->addWidget(new QLabel(QStringLiteral("Au :"), this));
    controls->addWidget(m_toEdit);
    controls->addWidget(new QLabel(QStringLiteral("Compte :"), this));
    controls->addWidget(m_accountCombo);
    controls->addStretch();

    auto *grid = new QGridLayout();
    m_pieChart = new CategoryPieChart(this);
    m_lineChart = new BalanceLineChart(this);
    m_barChart = new BudgetBarChart(this);

    grid->addWidget(m_pieChart, 0, 0);
    grid->addWidget(m_lineChart, 0, 1);
    grid->addWidget(m_barChart, 1, 0, 1, 2);

    layout->addLayout(controls);
    layout->addLayout(grid, 1);

    connect(m_fromEdit, &QDateEdit::dateChanged, this, &ChartsView::refresh);
    connect(m_toEdit, &QDateEdit::dateChanged, this, &ChartsView::refresh);
    connect(m_accountCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &ChartsView::refresh);
    connect(&m_context.transactions(), &TransactionService::transactionsChanged, this, &ChartsView::refresh);
    connect(&m_context.budgets(), &BudgetService::budgetsChanged, this, &ChartsView::refresh);
    connect(&m_context.accounts(), &AccountService::accountsChanged, this, &ChartsView::refresh);
    connect(&m_context, &AppContext::dataReset, this, &ChartsView::refresh);

    refresh();
}

void ChartsView::refresh()
{
    const int prevAcc = m_accountCombo->currentData().toInt();
    m_accountCombo->blockSignals(true);
    m_accountCombo->clear();
    m_accountCombo->addItem(QStringLiteral("Tous les comptes"), 0);
    for (const Account &acc : m_context.accounts().findAll()) {
        m_accountCombo->addItem(acc.name, acc.id);
    }
    const int idx = m_accountCombo->findData(prevAcc);
    m_accountCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    m_accountCombo->blockSignals(false);

    const QDate from = m_fromEdit->date();
    const QDate to = m_toEdit->date();
    const int accountId = m_accountCombo->currentData().toInt();

    m_pieChart->setData(m_context.statistics().expensesByCategory(from, to),
                        QStringLiteral("Dépenses par catégorie"));
    m_lineChart->setData(m_context.statistics().balanceHistory(accountId, from, to),
                         QStringLiteral("Évolution du solde"));
    m_barChart->setData(m_context.budgets().allStatuses(to));
}
