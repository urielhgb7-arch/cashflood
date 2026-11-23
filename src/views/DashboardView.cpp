/**
 * @file DashboardView.cpp
 * @brief Implémentation du tableau de bord financier (B2).
 * @author Groupe 08
 */

#include "views/DashboardView.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/StatisticsService.h"
#include "services/TransactionService.h"
#include "utils/AppInfo.h"
#include "views/BalanceLineChart.h"
#include "views/CategoryPieChart.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QStringList>
#include <QVBoxLayout>
#include <QVariant>

namespace {

QFrame *makeKpiCard(const QString &title, QLabel *&valueOut, QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setProperty("card", true);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 10, 14, 10);

    auto *titleLbl = new QLabel(title, card);
    titleLbl->setStyleSheet(QStringLiteral("color: #64748B; font-size: 12px;"));
    valueOut = new QLabel(QStringLiteral("0 XOF"), card);
    valueOut->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 700;"));

    layout->addWidget(titleLbl);
    layout->addWidget(valueOut);
    return card;
}

} // namespace

DashboardView::DashboardView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);
    kpiRow->addWidget(makeKpiCard(QStringLiteral("Solde total"), m_totalBalanceLabel, this));
    kpiRow->addWidget(makeKpiCard(QStringLiteral("Revenus du mois"), m_monthIncomeLabel, this));
    kpiRow->addWidget(makeKpiCard(QStringLiteral("Dépenses du mois"), m_monthExpenseLabel, this));
    kpiRow->addWidget(makeKpiCard(QStringLiteral("Solde net du mois"), m_monthNetLabel, this));

    m_alertsLabel = new QLabel(this);
    m_alertsLabel->setWordWrap(true);
    m_alertsLabel->setStyleSheet(QStringLiteral("padding: 8px 12px; border-radius: 8px;"));

    auto *chartsRow = new QHBoxLayout();
    chartsRow->setSpacing(12);
    m_pieChart = new CategoryPieChart(this);
    m_lineChart = new BalanceLineChart(this);
    chartsRow->addWidget(m_pieChart, 1);
    chartsRow->addWidget(m_lineChart, 1);

    layout->addLayout(kpiRow);
    layout->addWidget(m_alertsLabel);
    layout->addLayout(chartsRow, 1);

    connect(&m_context.transactions(), &TransactionService::transactionsChanged, this, &DashboardView::refresh);
    connect(&m_context.accounts(), &AccountService::accountsChanged, this, &DashboardView::refresh);
    connect(&m_context.budgets(), &BudgetService::budgetsChanged, this, &DashboardView::refresh);
    connect(&m_context, &AppContext::dataReset, this, &DashboardView::refresh);

    refresh();
}

void DashboardView::refresh()
{
    const QDate today = QDate::currentDate();
    const MonthlySummary summary = m_context.statistics().monthlySummary(today);

    m_totalBalanceLabel->setText(AppInfo::formatAmount(m_context.accounts().totalBalance()));
    m_monthIncomeLabel->setText(AppInfo::formatAmount(summary.income));
    m_monthIncomeLabel->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 700; color: #15803D;"));
    m_monthExpenseLabel->setText(AppInfo::formatAmount(summary.expenses));
    m_monthExpenseLabel->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 700; color: #DC2626;"));
    m_monthNetLabel->setText(AppInfo::formatAmount(summary.net));

    // Synthèse des budgets en alerte (>= 80% ou dépassés)
    QStringList alerts;
    for (const BudgetStatus &st : m_context.budgets().allStatuses(today)) {
        if (!st.budget.active) {
            continue;
        }
        if (st.overLimit) {
            alerts.append(QStringLiteral("Dépassé : %1 (%2 %)")
                              .arg(st.budget.name, QString::number(st.percentUsed * 100.0, 'f', 0)));
        } else if (st.percentUsed >= 0.8) {
            alerts.append(QStringLiteral("Proche du plafond : %1 (%2 %)")
                              .arg(st.budget.name, QString::number(st.percentUsed * 100.0, 'f', 0)));
        }
    }

    if (alerts.isEmpty()) {
        m_alertsLabel->setText(QStringLiteral("Tous les budgets actifs sont sous contrôle."));
        m_alertsLabel->setStyleSheet(
            QStringLiteral("background-color: #ECFDF5; color: #065F46; padding: 8px 12px; border-radius: 8px;"));
    } else {
        m_alertsLabel->setText(QStringLiteral("Alertes budgets : ") + alerts.join(QStringLiteral(" · ")));
        m_alertsLabel->setStyleSheet(
            QStringLiteral("background-color: #FEF2F2; color: #991B1B; padding: 8px 12px; border-radius: 8px; font-weight: 600;"));
    }

    m_pieChart->setData(summary.topExpenses, QStringLiteral("Dépenses du mois"));
    m_lineChart->setData(m_context.statistics().balanceHistory(0, today.addMonths(-5), today),
                         QStringLiteral("Solde sur 6 mois"));
}
