/**
 * @file ChartsView.cpp
 * @brief Implémentation de la vue analytique : graphiques QtCharts, Heatmap GitHub, Sankey et projection FIRE.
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
#include "utils/AppInfo.h"
#include "views/BalanceLineChart.h"
#include "views/BudgetBarChart.h"
#include "views/CategoryPieChart.h"
#include "views/DebtBarChart.h"
#include "views/GitHubHeatmapWidget.h"
#include "views/RichDateEdit.h"
#include "views/SankeyFlowWidget.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QVariant>
#include <QtMath>

namespace {

QFrame *wrapChartCard(QWidget *chartWidget, QWidget *parent, int minH = 260)
{
    auto *card = new QFrame(parent);
    card->setProperty("card", true);
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(10, 10, 10, 10);
    chartWidget->setParent(card);
    chartWidget->setMinimumHeight(minH);
    lay->addWidget(chartWidget);
    return card;
}

} // namespace

ChartsView::ChartsView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("scrollContent"));
    scroll->setWidget(content);
    outer->addWidget(scroll);

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(24, 18, 24, 24);
    layout->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("Graphiques, Heatmap & Flux Financiers"), content);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(
        QStringLiteral("Répartition par catégorie, flux Sankey des revenus, activité GitHub quotidienne et projection patrimoine FIRE."),
        content);
    subtitle->setProperty("pageSubtitle", true);

    auto *controlsCard = new QFrame(content);
    controlsCard->setProperty("card", true);
    auto *controls = new QHBoxLayout(controlsCard);
    controls->setContentsMargins(14, 10, 14, 10);
    controls->setSpacing(10);

    m_fromEdit = new RichDateEdit(QDate::currentDate().addMonths(-5), controlsCard);
    m_toEdit = new RichDateEdit(QDate::currentDate(), controlsCard);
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

    // Heatmap exacte GitHub + Flux Sankey
    m_heatmap = new GitHubHeatmapWidget(content);
    m_sankey = new SankeyFlowWidget(content);

    auto *grid = new QGridLayout();
    grid->setSpacing(14);
    m_pieChart = new CategoryPieChart(content);
    m_lineChart = new BalanceLineChart(content);
    m_barChart = new BudgetBarChart(content);
    m_debtChart = new DebtBarChart(content);

    grid->addWidget(wrapChartCard(m_pieChart, content), 0, 0);
    grid->addWidget(wrapChartCard(m_lineChart, content), 0, 1);
    grid->addWidget(wrapChartCard(m_barChart, content), 1, 0);
    grid->addWidget(wrapChartCard(m_debtChart, content), 1, 1);

    // Carte Projection Patrimoine Net & FIRE
    auto *fireCard = new QFrame(content);
    fireCard->setProperty("card", true);
    auto *fireLay = new QVBoxLayout(fireCard);
    fireLay->setContentsMargins(16, 14, 16, 14);
    fireLay->setSpacing(10);
    auto *fireTitle = new QLabel(QStringLiteral("Projection Patrimoine Net & Indépendance Financière (FIRE)"), fireCard);
    fireTitle->setProperty("sectionTitle", true);

    auto *fireControls = new QHBoxLayout();
    m_fireMonthlySpin = new QSpinBox(fireCard);
    m_fireMonthlySpin->setRange(0, 50000000);
    m_fireMonthlySpin->setSingleStep(10000);
    m_fireMonthlySpin->setSuffix(QStringLiteral(" XOF/mois"));
    m_fireMonthlySpin->setValue(100000);

    m_fireRateSpin = new QDoubleSpinBox(fireCard);
    m_fireRateSpin->setRange(0.0, 25.0);
    m_fireRateSpin->setSingleStep(0.5);
    m_fireRateSpin->setSuffix(QStringLiteral(" %/an"));
    m_fireRateSpin->setValue(8.0);

    m_fireYearsSpin = new QSpinBox(fireCard);
    m_fireYearsSpin->setRange(1, 40);
    m_fireYearsSpin->setSuffix(QStringLiteral(" ans"));
    m_fireYearsSpin->setValue(10);

    fireControls->addWidget(new QLabel(QStringLiteral("Épargne mensuelle :"), fireCard));
    fireControls->addWidget(m_fireMonthlySpin);
    fireControls->addWidget(new QLabel(QStringLiteral("Rendement annuel :"), fireCard));
    fireControls->addWidget(m_fireRateSpin);
    fireControls->addWidget(new QLabel(QStringLiteral("Horizon :"), fireCard));
    fireControls->addWidget(m_fireYearsSpin);
    fireControls->addStretch();

    m_fireResultLabel = new QLabel(fireCard);
    m_fireResultLabel->setWordWrap(true);
    m_fireResultLabel->setProperty("alertState", QStringLiteral("ok"));

    fireLay->addWidget(fireTitle);
    fireLay->addLayout(fireControls);
    fireLay->addWidget(m_fireResultLabel);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(controlsCard);
    layout->addWidget(wrapChartCard(m_heatmap, content, 185));
    layout->addWidget(wrapChartCard(m_sankey, content, 240));
    layout->addLayout(grid);
    layout->addWidget(fireCard);

    connect(m_fromEdit, &RichDateEdit::dateChanged, this, &ChartsView::refresh);
    connect(m_toEdit, &RichDateEdit::dateChanged, this, &ChartsView::refresh);
    connect(m_fromEdit, &RichDateEdit::weekRangeSelected, this, [this](const QDate &mon, const QDate &sun) {
        m_fromEdit->setDate(mon);
        m_toEdit->setDate(sun);
        refresh();
    });
    connect(m_heatmap, &GitHubHeatmapWidget::yearChanged, this, &ChartsView::refreshHeatmap);
    connect(m_accountCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &ChartsView::refresh);
    connect(m_pieKindCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &ChartsView::refresh);
    connect(m_fireMonthlySpin, qOverload<int>(&QSpinBox::valueChanged), this, &ChartsView::updateFireProjection);
    connect(m_fireRateSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &ChartsView::updateFireProjection);
    connect(m_fireYearsSpin, qOverload<int>(&QSpinBox::valueChanged), this, &ChartsView::updateFireProjection);

    connect(&m_context.transactions(), &TransactionService::transactionsChanged, this, &ChartsView::refresh);
    connect(&m_context.budgets(), &BudgetService::budgetsChanged, this, &ChartsView::refresh);
    connect(&m_context.debts(), &DebtService::debtsChanged, this, &ChartsView::refresh);
    connect(&m_context.accounts(), &AccountService::accountsChanged, this, &ChartsView::refresh);
    connect(&m_context, &AppContext::dataReset, this, &ChartsView::refresh);
    connect(&m_context.settings(), &SettingsService::privacyModeChanged, this, &ChartsView::refresh);
    connect(&m_context.settings(), &SettingsService::themeModeChanged, this, [this](ThemeMode mode) {
        m_pieChart->applyTheme(mode);
        m_lineChart->applyTheme(mode);
        m_barChart->applyTheme(mode);
        m_debtChart->applyTheme(mode);
        m_heatmap->setThemeMode(mode);
        m_sankey->setThemeMode(mode);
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
    const bool privacy = m_context.settings().privacyModeEnabled();

    m_pieChart->setData(
        showIncome ? m_context.statistics().incomeByCategory(from, to)
                   : m_context.statistics().expensesByCategory(from, to),
        showIncome ? QStringLiteral("Revenus par catégorie")
                   : QStringLiteral("Dépenses par catégorie"));
    m_lineChart->setData(m_context.statistics().balanceHistory(accountId, from, to),
                         QStringLiteral("Évolution du solde"));
    m_barChart->setData(m_context.budgets().allStatuses(to));
    m_debtChart->setData(m_context.debts().findAll());

    const MonthlySummary ms = m_context.statistics().monthlySummary(to);
    m_sankey->setPrivacyMode(privacy);
    m_sankey->setFlowData(ms.income, ms.topExpenses, ms.expenses);

    m_heatmap->setPrivacyMode(privacy);
    refreshHeatmap(m_heatmap->selectedYear());
    updateFireProjection();

    const ThemeMode mode = m_context.settings().themeMode();
    m_pieChart->applyTheme(mode);
    m_lineChart->applyTheme(mode);
    m_barChart->applyTheme(mode);
    m_debtChart->applyTheme(mode);
    m_heatmap->setThemeMode(mode);
    m_sankey->setThemeMode(mode);
}

void ChartsView::refreshHeatmap(int year)
{
    m_heatmap->setYearCashFlow(year, m_context.statistics().dailyCashFlow(QDate(year, 1, 1), QDate(year, 12, 31)));
}

void ChartsView::updateFireProjection()
{
    const qint64 assets = m_context.accounts().rawTotalBalance();
    qint64 debt = 0;
    for (const Debt &d : m_context.debts().findAll()) {
        if (d.kind == DebtKind::Payable && !d.isSettled()) {
            debt += d.remainingAmount();
        }
    }
    const qint64 netWorthVal = assets - debt;
    const double netWorthStart = static_cast<double>(netWorthVal);
    const double monthlyAdd = static_cast<double>(m_fireMonthlySpin->value());
    const double rMonth = (m_fireRateSpin->value() / 100.0) / 12.0;
    const int months = m_fireYearsSpin->value() * 12;

    double capital = netWorthStart;
    for (int m = 0; m < months; ++m) {
        capital = capital * (1.0 + rMonth) + monthlyAdd;
    }
    const qint64 projected = static_cast<qint64>(qRound64(capital));
    const qint64 safeMonthly4Pct = static_cast<qint64>(qRound64(qMax(0.0, capital * 0.04) / 12.0));

    if (m_context.settings().privacyModeEnabled()) {
        m_fireResultLabel->setText(QStringLiteral("Mode Discret actif : désactivez-le (Ctrl+H) pour afficher la projection FIRE."));
        return;
    }

    const MonthlySummary ms = m_context.statistics().monthlySummary(QDate::currentDate());
    const QString warnSuffix = (ms.expenses > ms.income)
                                   ? QStringLiteral("<br/><b>Avertissement :</b> dépenses supérieures aux gains ce mois (-%1).")
                                         .arg(AppInfo::formatAmount(ms.expenses - ms.income))
                                   : QString();

    m_fireResultLabel->setProperty("alertState", (netWorthVal < 0 || ms.expenses > ms.income) ? QStringLiteral("danger") : QStringLiteral("ok"));
    m_fireResultLabel->setText(
        QStringLiteral("Valeur nette actuelle : <b>%1</b>  |  Capital projeté dans %2 ans : <b>%3</b>  |  Rente mensuelle sûre (règle des 4 %) : <b>%4 / mois</b>%5")
            .arg(AppInfo::formatAmount(netWorthVal))
            .arg(m_fireYearsSpin->value())
            .arg(AppInfo::formatAmount(projected), AppInfo::formatAmount(safeMonthly4Pct), warnSuffix));
}
