/**
 * @file DashboardView.cpp
 * @brief Implémentation du tableau de bord bento adaptatif clair/sombre (B2).
 * @author Groupe 08
 */

#include "views/DashboardView.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/SettingsService.h"
#include "services/StatisticsService.h"
#include "services/TransactionService.h"
#include "utils/AppInfo.h"
#include "views/BalanceLineChart.h"
#include "views/CategoryPieChart.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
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
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(6);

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
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(16);

    // --- En-tête éditorial de page ---
    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *pageTitle = new QLabel(QStringLiteral("Tableau de bord"), this);
    pageTitle->setProperty("pageTitle", true);
    m_subtitleLabel = new QLabel(this);
    m_subtitleLabel->setProperty("pageSubtitle", true);
    titleCol->addWidget(pageTitle);
    titleCol->addWidget(m_subtitleLabel);

    auto *addTxBtn = new QPushButton(QStringLiteral("+ Nouvelle transaction"), this);
    addTxBtn->setProperty("primary", true);
    addTxBtn->setCursor(Qt::PointingHandCursor);
    auto *accountsBtn = new QPushButton(QStringLiteral("Gérer les comptes"), this);
    accountsBtn->setCursor(Qt::PointingHandCursor);

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(accountsBtn);
    headerRow->addWidget(addTxBtn);

    // --- Bandeau d'accueil affiché automatiquement quand la base est encore vide ---
    m_welcomeBanner = new QFrame(this);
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

    // --- Grille Bento KPI (1 carte Hero Solde + 3 cartes mensuelles) ---
    auto *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);

    auto *heroCard = new QFrame(this);
    heroCard->setProperty("heroCard", true);
    auto *heroLayout = new QVBoxLayout(heroCard);
    heroLayout->setContentsMargins(18, 14, 18, 14);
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
    kpiRow->addWidget(makeKpiCard(QStringLiteral("REVENUS DU MOIS"), QStringLiteral("income"), m_monthIncomeLabel, this), 1);
    kpiRow->addWidget(makeKpiCard(QStringLiteral("DÉPENSES DU MOIS"), QStringLiteral("expense"), m_monthExpenseLabel, this), 1);
    kpiRow->addWidget(makeKpiCard(QStringLiteral("SOLDE NET DU MOIS"), QStringLiteral("true"), m_monthNetLabel, this), 1);

    // --- Bandeau d'aperçu rapide de TOUS les comptes ---
    auto *accountsHeader = new QLabel(QStringLiteral("Mes comptes"), this);
    accountsHeader->setProperty("sectionTitle", true);
    m_accountsStripLayout = new QHBoxLayout();
    m_accountsStripLayout->setSpacing(12);

    // --- Bandeau d'alertes budgétaires (stylé par propriété dynamique alertState) ---
    m_alertsLabel = new QLabel(this);
    m_alertsLabel->setWordWrap(true);

    // --- Deux graphiques encadrés dans des cartes propres ---
    auto *chartsRow = new QHBoxLayout();
    chartsRow->setSpacing(14);

    auto *pieCard = new QFrame(this);
    pieCard->setProperty("card", true);
    auto *pieCardLayout = new QVBoxLayout(pieCard);
    pieCardLayout->setContentsMargins(10, 10, 10, 10);
    m_pieChart = new CategoryPieChart(pieCard);
    pieCardLayout->addWidget(m_pieChart);

    auto *lineCard = new QFrame(this);
    lineCard->setProperty("card", true);
    auto *lineCardLayout = new QVBoxLayout(lineCard);
    lineCardLayout->setContentsMargins(10, 10, 10, 10);
    m_lineChart = new BalanceLineChart(lineCard);
    lineCardLayout->addWidget(m_lineChart);

    chartsRow->addWidget(pieCard, 1);
    chartsRow->addWidget(lineCard, 1);

    layout->addLayout(headerRow);
    layout->addWidget(m_welcomeBanner);
    layout->addLayout(kpiRow);
    layout->addWidget(accountsHeader);
    layout->addLayout(m_accountsStripLayout);
    layout->addWidget(m_alertsLabel);
    layout->addLayout(chartsRow, 1);

    connect(addTxBtn, &QPushButton::clicked, this, &DashboardView::requestAddTransaction);
    connect(accountsBtn, &QPushButton::clicked, this, &DashboardView::requestOpenAccounts);
    connect(firstAccBtn, &QPushButton::clicked, this, &DashboardView::requestOpenAccounts);
    connect(demoBtn, &QPushButton::clicked, this, &DashboardView::requestLoadDemo);
    connect(&m_context.transactions(), &TransactionService::transactionsChanged, this, &DashboardView::refresh);
    connect(&m_context.accounts(), &AccountService::accountsChanged, this, &DashboardView::refresh);
    connect(&m_context.budgets(), &BudgetService::budgetsChanged, this, &DashboardView::refresh);
    connect(&m_context, &AppContext::dataReset, this, &DashboardView::refresh);
    connect(&m_context.settings(), &SettingsService::themeModeChanged,
            this, &DashboardView::applyThemeToCharts);

    refresh();
}

void DashboardView::refresh()
{
    const QDate today = QDate::currentDate();
    const QLocale fr(QLocale::French);
    m_subtitleLabel->setText(QStringLiteral("Synthèse financière · %1 %2")
                                 .arg(fr.monthName(today.month()))
                                 .arg(today.year()));

    const QList<Account> accounts = m_context.accounts().findAll();
    m_welcomeBanner->setVisible(accounts.isEmpty());

    const MonthlySummary summary = m_context.statistics().monthlySummary(today);

    m_totalBalanceLabel->setText(AppInfo::formatAmount(m_context.accounts().totalBalance()));
    m_accountsCountLabel->setText(QStringLiteral("%1 compte(s) actif(s)").arg(accounts.size()));
    m_monthIncomeLabel->setText(AppInfo::formatAmount(summary.income));
    m_monthExpenseLabel->setText(AppInfo::formatAmount(summary.expenses));
    m_monthNetLabel->setText(AppInfo::formatAmount(summary.net));

    rebuildAccountStrip();

    // Synthèse des budgets en alerte (>= 80% ou dépassés) sans couleurs figées en dur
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
        m_alertsLabel->setText(QStringLiteral("Budgets : tous les plafonds actifs sont sous contrôle."));
        m_alertsLabel->setProperty("alertState", QStringLiteral("ok"));
    } else {
        m_alertsLabel->setText(QStringLiteral("Alertes budgets : ") + alerts.join(QStringLiteral("  ·  ")));
        m_alertsLabel->setProperty("alertState", QStringLiteral("warn"));
    }
    m_alertsLabel->style()->unpolish(m_alertsLabel);
    m_alertsLabel->style()->polish(m_alertsLabel);

    m_pieChart->setData(summary.topExpenses, QStringLiteral("Dépenses du mois"));
    m_lineChart->setData(m_context.statistics().balanceHistory(0, today.addMonths(-5), today),
                         QStringLiteral("Évolution du solde (6 mois)"));
    applyThemeToCharts(m_context.settings().themeMode());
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

    const int maxShown = qMin(4, accounts.size());
    for (int i = 0; i < maxShown; ++i) {
        const Account &acc = accounts.at(i);
        const qint64 bal = m_context.accounts().balanceOf(acc.id);
        const QString accent = acc.color.isEmpty() ? QStringLiteral("#0D9488") : acc.color;

        auto *card = new QFrame(this);
        card->setProperty("card", true);
        auto *row = new QHBoxLayout(card);
        row->setContentsMargins(0, 10, 14, 10);
        row->setSpacing(12);

        // Bandeau vertical couleur du compte
        auto *stripe = new QFrame(card);
        stripe->setFixedWidth(5);
        stripe->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 2px;").arg(accent));

        auto *info = new QVBoxLayout();
        info->setSpacing(2);
        auto *nameLbl = new QLabel(acc.name, card);
        nameLbl->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px; background: transparent;"));
        auto *typeLbl = new QLabel(accountTypeName(acc.type), card);
        typeLbl->setProperty("muted", true);
        auto *balLbl = new QLabel(AppInfo::formatAmount(bal, acc.currency), card);
        balLbl->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 15px; background: transparent;"));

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
}
