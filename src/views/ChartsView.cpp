/**
 * @file ChartsView.cpp
 * @brief Implémentation soignée de la vue des graphiques analytiques adaptatifs clair/sombre (B2).
 * @author Groupe 08
 */

#include "views/ChartsView.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/DebtService.h"
#include "services/SettingsService.h"
#include "services/StatisticsService.h"
#include "services/TransactionService.h"
#include "views/BalanceLineChart.h"
#include "views/BudgetBarChart.h"
#include "views/CategoryPieChart.h"
#include "views/DebtBarChart.h"

#include <QComboBox>
#include <QDateEdit>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QVariant>

namespace {

QFrame *wrapChartCard(QWidget *chartWidget, QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setProperty("card", true);
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(10, 10, 10, 10);
    chartWidget->setParent(card);
    lay->addWidget(chartWidget);
    return card;
}

} // namespace

ChartsView::ChartsView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("Graphiques & Analyses"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(QStringLiteral("Analysez dépenses, revenus, tendance de votre solde, budgets et dettes."), this);
    subtitle->setProperty("pageSubtitle", true);

    auto *controlsCard = new QFrame(this);
    controlsCard->setProperty("card", true);
    auto *controls = new QHBoxLayout(controlsCard);
    controls->setContentsMargins(14, 10, 14, 10);
    controls->setSpacing(10);

    m_fromEdit = new QDateEdit(QDate::currentDate().addMonths(-5), controlsCard);
    m_fromEdit->setCalendarPopup(true);
    m_fromEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_toEdit = new QDateEdit(QDate::currentDate(), controlsCard);
    m_toEdit->setCalendarPopup(true);
    m_toEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_accountCombo = new QComboBox(controlsCard);

    m_pieKindCombo = new QComboBox(controlsCard);
    m_pieKindCombo->addItem(QStringLiteral("Dépenses"), 0);
    m_pieKindCombo->addItem(QStringLiteral("Revenus"), 1);

    controls->addWidget(new QLabel(QStringLiteral("Du :"), controlsCard));
    controls->addWidget(m_fromEdit);
    controls->addWidget(new QLabel(QStringLiteral("Au :"), controlsCard));
    controls->addWidget(m_toEdit);
    controls->addWidget(new QLabel(QStringLiteral("Compte :"), controlsCard));
    controls->addWidget(m_accountCombo);
    controls->addWidget(new QLabel(QStringLiteral("Répartition :"), controlsCard));
    controls->addWidget(m_pieKindCombo);
    controls->addStretch();

    auto *grid = new QGridLayout();
    grid->setSpacing(14);
    m_pieChart = new CategoryPieChart(this);
    m_lineChart = new BalanceLineChart(this);
    m_barChart = new BudgetBarChart(this);
    m_debtChart = new DebtBarChart(this);

    grid->addWidget(wrapChartCard(m_pieChart, this), 0, 0);
    grid->addWidget(wrapChartCard(m_lineChart, this), 0, 1);
    grid->addWidget(wrapChartCard(m_barChart, this), 1, 0);
    grid->addWidget(wrapChartCard(m_debtChart, this), 1, 1);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(controlsCard);
    layout->addLayout(grid, 1);

    connect(m_fromEdit, &QDateEdit::dateChanged, this, &ChartsView::refresh);
    connect(m_toEdit, &QDateEdit::dateChanged, this, &ChartsView::refresh);
    connect(m_accountCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &ChartsView::refresh);
    connect(m_pieKindCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &ChartsView::refresh);
    connect(&m_context.transactions(), &TransactionService::transactionsChanged, this, &ChartsView::refresh);
    connect(&m_context.budgets(), &BudgetService::budgetsChanged, this, &ChartsView::refresh);
    connect(&m_context.debts(), &DebtService::debtsChanged, this, &ChartsView::refresh);
    connect(&m_context.accounts(), &AccountService::accountsChanged, this, &ChartsView::refresh);
    connect(&m_context, &AppContext::dataReset, this, &ChartsView::refresh);
    connect(&m_context.settings(), &SettingsService::themeModeChanged, this, [this](ThemeMode mode) {
        m_pieChart->applyTheme(mode);
        m_lineChart->applyTheme(mode);
        m_barChart->applyTheme(mode);
        m_debtChart->applyTheme(mode);
    });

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
    const bool showIncome = (m_pieKindCombo->currentData().toInt() == 1);

    m_pieChart->setData(
        showIncome ? m_context.statistics().incomeByCategory(from, to)
                   : m_context.statistics().expensesByCategory(from, to),
        showIncome ? QStringLiteral("Revenus par catégorie")
                   : QStringLiteral("Dépenses par catégorie"));
    m_lineChart->setData(m_context.statistics().balanceHistory(accountId, from, to),
                         QStringLiteral("Évolution du solde"));
    m_barChart->setData(m_context.budgets().allStatuses(to));
    m_debtChart->setData(m_context.debts().findAll());

    const ThemeMode mode = m_context.settings().themeMode();
    m_pieChart->applyTheme(mode);
    m_lineChart->applyTheme(mode);
    m_barChart->applyTheme(mode);
    m_debtChart->applyTheme(mode);
}
