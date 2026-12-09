/**
 * @file DashboardView.cpp
 * @brief Implémentation du tableau de bord 60/30/10 avec Reste à vivre, Score Santé et Heatmap GitHub.
 * @author Groupe 08
 */

#include "views/DashboardView.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/DebtService.h"
#include "services/SettingsService.h"
#include "services/StatisticsService.h"
#include "services/TransactionService.h"
#include "utils/AppInfo.h"
#include "views/BalanceLineChart.h"
#include "views/CategoryPieChart.h"
#include "views/GitHubHeatmapWidget.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QStringList>
#include <QStyle>
#include <QVBoxLayout>
#include <QVariant>

namespace {

QFrame *makeKpiCard(const QString &title,
                    const QString &valueVariant,
                    QLabel *&valueOut,
                    QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setProperty("kpiCard", true);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 13, 16, 13);
    layout->setSpacing(5);

    auto *titleLbl = new QLabel(title, card);
    titleLbl->setProperty("kpiTitle", true);
    valueOut = new QLabel(QStringLiteral("0 XOF"), card);
    valueOut->setProperty("kpiValue", valueVariant);

    layout->addWidget(titleLbl);
    layout->addWidget(valueOut);
    return card;
}

QString accountTypeName(AccountType type)
{
    switch (type) {
    case AccountType::Bank:
        return QStringLiteral("Banque");
    case AccountType::MobileMoney:
        return QStringLiteral("Mobile Money");
    case AccountType::Savings:
        return QStringLiteral("Épargne");
    case AccountType::Wallet:
        return QStringLiteral("Portefeuille");
    case AccountType::Other:
        return QStringLiteral("Autre");
    }
    return QStringLiteral("Autre");
}

} // namespace

DashboardView::DashboardView(AppContext &context, QWidget *parent)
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
    layout->setSpacing(15);

    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *pageTitle = new QLabel(QStringLiteral("Tableau de bord"), content);
    pageTitle->setProperty("pageTitle", true);
    m_subtitleLabel = new QLabel(content);
    m_subtitleLabel->setProperty("pageSubtitle", true);
    titleCol->addWidget(pageTitle);
    titleCol->addWidget(m_subtitleLabel);

    auto *addTxBtn = new QPushButton(QStringLiteral("+ Nouvelle transaction"), content);
    addTxBtn->setProperty("primary", true);
    addTxBtn->setCursor(Qt::PointingHandCursor);
    auto *accountsBtn = new QPushButton(QStringLiteral("Gérer les comptes"), content);
    accountsBtn->setCursor(Qt::PointingHandCursor);

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(accountsBtn);
    headerRow->addWidget(addTxBtn);

    m_welcomeBanner = new QFrame(content);
    m_welcomeBanner->setProperty("banner", QStringLiteral("welcome"));
    auto *welcomeLayout = new QHBoxLayout(m_welcomeBanner);
    welcomeLayout->setContentsMargins(16, 12, 16, 12);
    welcomeLayout->setSpacing(12);
    auto *welcomeText = new QLabel(
        QStringLiteral("<b>Bienvenue dans Ca$hfl00d !</b> Votre base est vide : créez votre premier compte ou chargez les données de démonstration pour explorer tous les écrans."),
        m_welcomeBanner);
    welcomeText->setWordWrap(true);
    welcomeText->setStyleSheet(QStringLiteral("background: transparent;"));
    auto *demoBtn = new QPushButton(QStringLiteral("Charger les données de démo"), m_welcomeBanner);
    demoBtn->setProperty("primary", true);
    demoBtn->setCursor(Qt::PointingHandCursor);
    auto *firstAccBtn = new QPushButton(QStringLiteral("Créer un compte"), m_welcomeBanner);
    firstAccBtn->setCursor(Qt::PointingHandCursor);
    welcomeLayout->addWidget(welcomeText, 1);
    welcomeLayout->addWidget(firstAccBtn);
    welcomeLayout->addWidget(demoBtn);

    // Grille Bento KPI (60/30/10 strict)
    auto *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);

    auto *heroCard = new QFrame(content);
    heroCard->setProperty("heroCard", true);
    auto *heroLayout = new QVBoxLayout(heroCard);
    heroLayout->setContentsMargins(18, 13, 18, 13);
    heroLayout->setSpacing(4);
    auto *heroLbl = new QLabel(QStringLiteral("SOLDE TOTAL CONSOLIDÉ"), heroCard);
    heroLbl->setProperty("heroLabel", true);
    m_totalBalanceLabel = new QLabel(QStringLiteral("0 XOF"), heroCard);
    m_totalBalanceLabel->setProperty("heroValue", true);
    m_accountsCountLabel = new QLabel(QStringLiteral("0 compte actif"), heroCard);
    m_accountsCountLabel->setProperty("heroSub", true);
    heroLayout->addWidget(heroLbl);
    heroLayout->addWidget(m_totalBalanceLabel);
    heroLayout->addWidget(m_accountsCountLabel);

    kpiRow->addWidget(heroCard, 2);
    kpiRow->addWidget(makeKpiCard(QStringLiteral("RESTE À VIVRE / JOUR"), QStringLiteral("true"), m_safeToSpendLabel, content), 1);
    kpiRow->addWidget(makeKpiCard(QStringLiteral("SCORE SANTÉ"), QStringLiteral("true"), m_healthScoreLabel, content), 1);
    kpiRow->addWidget(makeKpiCard(QStringLiteral("REVENUS DU MOIS"), QStringLiteral("income"), m_monthIncomeLabel, content), 1);
    kpiRow->addWidget(makeKpiCard(QStringLiteral("DÉPENSES DU MOIS"), QStringLiteral("expense"), m_monthExpenseLabel, content), 1);

    auto *accountsHeader = new QLabel(QStringLiteral("Mes comptes"), content);
    accountsHeader->setProperty("sectionTitle", true);
    m_accountsStripLayout = new QHBoxLayout();
    m_accountsStripLayout->setSpacing(12);

    m_alertsLabel = new QLabel(content);
    m_alertsLabel->setWordWrap(true);

    // Carte Heatmap exacte GitHub
    auto *heatCard = new QFrame(content);
    heatCard->setProperty("card", true);
    auto *heatLay = new QVBoxLayout(heatCard);
    heatLay->setContentsMargins(12, 8, 12, 10);
    m_heatmap = new GitHubHeatmapWidget(heatCard);
    heatLay->addWidget(m_heatmap);

    // Graphiques Bento
    auto *chartsRow = new QHBoxLayout();
    chartsRow->setSpacing(14);

    auto *pieCard = new QFrame(content);
    pieCard->setProperty("card", true);
    auto *pieCardLayout = new QVBoxLayout(pieCard);
    pieCardLayout->setContentsMargins(10, 10, 10, 10);
    m_pieChart = new CategoryPieChart(pieCard);
    m_pieChart->setMinimumHeight(250);
    pieCardLayout->addWidget(m_pieChart);

    auto *lineCard = new QFrame(content);
    lineCard->setProperty("card", true);
    auto *lineCardLayout = new QVBoxLayout(lineCard);
    lineCardLayout->setContentsMargins(10, 10, 10, 10);
    m_lineChart = new BalanceLineChart(lineCard);
    m_lineChart->setMinimumHeight(250);
    lineCardLayout->addWidget(m_lineChart);

    chartsRow->addWidget(pieCard, 1);
    chartsRow->addWidget(lineCard, 1);

    layout->addLayout(headerRow);
    layout->addWidget(m_welcomeBanner);
    layout->addLayout(kpiRow);
    layout->addWidget(accountsHeader);
    layout->addLayout(m_accountsStripLayout);
    layout->addWidget(m_alertsLabel);
    layout->addWidget(heatCard);
    layout->addLayout(chartsRow);

    connect(addTxBtn, &QPushButton::clicked, this, &DashboardView::requestAddTransaction);
    connect(accountsBtn, &QPushButton::clicked, this, &DashboardView::requestOpenAccounts);
    connect(firstAccBtn, &QPushButton::clicked, this, &DashboardView::requestOpenAccounts);
    connect(demoBtn, &QPushButton::clicked, this, &DashboardView::requestLoadDemo);
    connect(m_heatmap, &GitHubHeatmapWidget::yearChanged, this, &DashboardView::refreshHeatmap);
    connect(&m_context.transactions(), &TransactionService::transactionsChanged, this, &DashboardView::refresh);
    connect(&m_context.accounts(), &AccountService::accountsChanged, this, &DashboardView::refresh);
    connect(&m_context.budgets(), &BudgetService::budgetsChanged, this, &DashboardView::refresh);
    connect(&m_context.debts(), &DebtService::debtsChanged, this, &DashboardView::refresh);
    connect(&m_context, &AppContext::dataReset, this, &DashboardView::refresh);
    connect(&m_context.settings(), &SettingsService::themeModeChanged,
            this, &DashboardView::applyThemeToCharts);
    connect(&m_context.settings(), &SettingsService::privacyModeChanged,
            this, &DashboardView::refresh);

    refresh();
}

void DashboardView::refresh()
{
    const QDate today = QDate::currentDate();
    const QLocale fr(QLocale::French);
    m_subtitleLabel->setText(QStringLiteral("Synthèse financière - %1 %2")
                                 .arg(fr.monthName(today.month()))
                                 .arg(today.year()));

    const QList<Account> accounts = m_context.accounts().findAll();
    m_welcomeBanner->setVisible(accounts.isEmpty());

    const bool privacy = m_context.settings().privacyModeEnabled();
    const MonthlySummary summary = m_context.statistics().monthlySummary(today);
    const qint64 totalBal = m_context.accounts().totalBalance();
    const qint64 rawBal = m_context.accounts().rawTotalBalance();
    const qint64 totalDeficit = m_context.accounts().totalDeficit();

    qint64 totalDebt = 0;
    qint64 upcomingPayables = 0;
    for (const Debt &d : m_context.debts().findAll()) {
        if (d.kind == DebtKind::Payable && !d.isSettled()) {
            totalDebt += d.remainingAmount();
            if (d.dueDate.isValid() && d.dueDate <= today.addDays(30)) {
                upcomingPayables += d.remainingAmount();
            }
        }
    }

    const qint64 netWorth = rawBal - totalDebt;
    const qint64 dailySafe = m_context.statistics().safeToSpendDaily(totalBal, upcomingPayables, today);

    QStringList alerts;
    bool hasCriticalAlert = false;
    if (summary.expenses > summary.income) {
        hasCriticalAlert = true;
        const qint64 monthDeficit = summary.expenses - summary.income;
        alerts.append(QStringLiteral("Dépenses supérieures aux gains ce mois (-%1 sur la valeur nette)")
                          .arg(privacy ? QStringLiteral("•••• XOF") : AppInfo::formatAmount(monthDeficit)));
    }
    if (netWorth < 0) {
        hasCriticalAlert = true;
        alerts.append(QStringLiteral("Valeur nette négative (%1)")
                          .arg(privacy ? QStringLiteral("•••• XOF") : AppInfo::formatAmount(netWorth)));
    }
    if (totalDeficit > 0) {
        hasCriticalAlert = true;
        alerts.append(QStringLiteral("Dépassements comptes anciens (%1 déduits de la valeur nette)")
                          .arg(privacy ? QStringLiteral("•••• XOF") : AppInfo::formatAmount(totalDeficit)));
    }
    for (const BudgetStatus &st : m_context.budgets().allStatuses(today)) {
        if (!st.budget.active) {
            continue;
        }
        if (st.overLimit) {
            hasCriticalAlert = true;
            alerts.append(QStringLiteral("Dépassé : %1 (%2 %)")
                              .arg(st.budget.name, QString::number(st.percentUsed * 100.0, 'f', 0)));
        } else if (st.percentUsed >= 0.8) {
            alerts.append(QStringLiteral("Proche du plafond : %1 (%2 %)")
                              .arg(st.budget.name, QString::number(st.percentUsed * 100.0, 'f', 0)));
        }
    }

    const int score = m_context.statistics().financialHealthScore(today, qMax<qint64>(0, rawBal), totalDebt, alerts.size());

    auto maskIfNeeded = [privacy](qint64 amt) {
        return privacy ? QStringLiteral("•••••• XOF") : AppInfo::formatAmount(amt);
    };

    m_totalBalanceLabel->setText(maskIfNeeded(totalBal));
    m_accountsCountLabel->setText(
        QStringLiteral("%1 compte(s) | Valeur nette : %2")
            .arg(accounts.size())
            .arg(maskIfNeeded(netWorth)));
    m_accountsCountLabel->setStyleSheet(
        (netWorth < 0) ? QStringLiteral("color: #F87171; font-weight: 700; background: transparent;")
                       : QString());
    m_safeToSpendLabel->setText(maskIfNeeded(dailySafe) + QStringLiteral("/j"));
    m_healthScoreLabel->setText(QStringLiteral("%1 / 100").arg(score));
    m_monthIncomeLabel->setText(maskIfNeeded(summary.income));
    m_monthExpenseLabel->setText(maskIfNeeded(summary.expenses));

    rebuildAccountStrip();

    if (alerts.isEmpty()) {
        m_alertsLabel->setVisible(false);
    } else {
        m_alertsLabel->setVisible(true);
        m_alertsLabel->setText(QStringLiteral("Alertes : ") + alerts.join(QStringLiteral("  |  ")));
        m_alertsLabel->setProperty("alertState", hasCriticalAlert ? QStringLiteral("danger") : QStringLiteral("warn"));
        m_alertsLabel->style()->unpolish(m_alertsLabel);
        m_alertsLabel->style()->polish(m_alertsLabel);
    }

    m_pieChart->setData(summary.topExpenses, QStringLiteral("Dépenses du mois"));
    m_lineChart->setData(m_context.statistics().balanceHistory(0, today.addMonths(-5), today),
                         QStringLiteral("Évolution du solde (6 mois)"));

    m_heatmap->setPrivacyMode(privacy);
    refreshHeatmap(m_heatmap->selectedYear());
    applyThemeToCharts(m_context.settings().themeMode());
}

void DashboardView::refreshHeatmap(int year)
{
    const QDate jan1(year, 1, 1);
    const QDate dec31(year, 12, 31);
    m_heatmap->setYearCashFlow(year, m_context.statistics().dailyCashFlow(jan1, dec31));
}

void DashboardView::rebuildAccountStrip()
{
    while (QLayoutItem *item = m_accountsStripLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    const QList<Account> accounts = m_context.accounts().findAll();
    if (accounts.isEmpty()) {
        auto *emptyLbl = new QLabel(QStringLiteral("Aucun compte configuré pour l'instant."), this);
        emptyLbl->setProperty("muted", true);
        m_accountsStripLayout->addWidget(emptyLbl);
        m_accountsStripLayout->addStretch();
        return;
    }

    const bool privacy = m_context.settings().privacyModeEnabled();
    const int maxShown = qMin(4, accounts.size());
    for (int i = 0; i < maxShown; ++i) {
        const Account &acc = accounts.at(i);
        const qint64 bal = m_context.accounts().balanceOf(acc.id);
        const QString accent = acc.color.isEmpty() ? QStringLiteral("#11130C") : acc.color;

        auto *card = new QFrame(this);
        card->setProperty("card", true);
        auto *row = new QHBoxLayout(card);
        row->setContentsMargins(0, 10, 14, 10);
        row->setSpacing(12);

        auto *stripe = new QFrame(card);
        stripe->setFixedWidth(5);
        stripe->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 2px;").arg(accent));

        auto *info = new QVBoxLayout();
        info->setSpacing(2);
        auto *nameLbl = new QLabel(acc.name, card);
        nameLbl->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px; background: transparent;"));
        auto *typeLbl = new QLabel(accountTypeName(acc.type), card);
        typeLbl->setProperty("muted", true);
        auto *balLbl = new QLabel(privacy ? QStringLiteral("•••••• %1").arg(acc.currency)
                                          : AppInfo::formatAmount(bal, acc.currency),
                                  card);
        balLbl->setProperty("mono", true);
        balLbl->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 14px; background: transparent;"));

        info->addWidget(nameLbl);
        info->addWidget(typeLbl);
        info->addWidget(balLbl);

        row->addWidget(stripe);
        row->addLayout(info, 1);
        m_accountsStripLayout->addWidget(card, 1);
    }
}

void DashboardView::applyThemeToCharts(ThemeMode mode)
{
    m_pieChart->applyTheme(mode);
    m_lineChart->applyTheme(mode);
    m_heatmap->setThemeMode(mode);
}
