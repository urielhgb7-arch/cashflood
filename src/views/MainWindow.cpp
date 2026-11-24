/**
 * @file MainWindow.cpp
 * @brief Implémentation de la fenêtre principale Ca$hfl00d avec interrupteur switch clair/sombre.
 * @author Groupe 08
 */

#include "views/MainWindow.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/RecurrenceService.h"
#include "services/SettingsService.h"
#include "services/TransactionService.h"
#include "utils/AppInfo.h"
#include "views/AccountView.h"
#include "views/BudgetView.h"
#include "views/CategoryView.h"
#include "views/ChartsView.h"
#include "views/DashboardView.h"
#include "views/ImportExportDialog.h"
#include "views/RecurringView.h"
#include "views/ReportDialog.h"
#include "views/SettingsDialog.h"
#include "views/StockView.h"
#include "views/TagManagerDialog.h"
#include "views/ThemeManager.h"
#include "views/ThemeSwitch.h"
#include "views/TransactionDialog.h"
#include "views/TransactionView.h"
#include "views/UiIcons.h"

#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QVariant>
#include <QWidget>

MainWindow::MainWindow(AppContext &context, QWidget *parent)
    : QMainWindow(parent)
    , m_context(context)
    , m_themeManager(new ThemeManager(context.settings(), this))
{
    setWindowTitle(AppInfo::displayName());
    setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon.png")));
    resize(1240, 780);
    setMinimumSize(960, 600);

    // Application immédiate du thème persisté (clair ou sombre)
    const ThemeMode initialMode = m_context.settings().themeMode();
    m_themeManager->apply(initialMode);

    setupNavigation();
    setupMenus();
    updateThemeChrome(initialMode);

    // Barre d'état allégée : ne s'affiche pas en permanence pour garder une fenêtre épurée
    statusBar()->hide();

    connect(&m_context.settings(), &SettingsService::themeModeChanged,
            this, &MainWindow::updateThemeChrome);
    connect(&m_context.budgets(), &BudgetService::budgetExceeded,
            this, &MainWindow::showBudgetAlert);
    connect(&m_context.accounts(), &AccountService::accountsChanged,
            this, &MainWindow::updateSidebarBalance);
    connect(&m_context, &AppContext::dataReset,
            this, &MainWindow::updateSidebarBalance);

    updateSidebarBalance();
}

void MainWindow::navigateToPage(int index)
{
    if (index >= 0 && index < m_navList->count()) {
        m_navList->setCurrentRow(index);
    }
}

void MainWindow::setupNavigation()
{
    auto *central = new QWidget(this);
    auto *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // --- Barre latérale structurée (logo, CTA rapide, navigation, solde, switch thème) ---
    auto *sidebar = new QFrame(central);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(232);

    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(12, 16, 12, 14);
    sideLayout->setSpacing(12);

    auto *brandRow = new QHBoxLayout();
    brandRow->setContentsMargins(6, 0, 6, 4);
    brandRow->setSpacing(10);

    auto *logoLabel = new QLabel(sidebar);
    logoLabel->setPixmap(QPixmap(QStringLiteral(":/icons/app_icon.png"))
                             .scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoLabel->setFixedSize(32, 32);
    logoLabel->setStyleSheet(QStringLiteral("background: transparent;"));

    auto *brandTitle = new QLabel(AppInfo::displayName(), sidebar);
    brandTitle->setObjectName(QStringLiteral("brandTitle"));

    brandRow->addWidget(logoLabel);
    brandRow->addWidget(brandTitle, 1);

    auto *quickAddBtn = new QPushButton(QStringLiteral("  Nouvelle transaction"), sidebar);
    quickAddBtn->setProperty("primary", true);
    quickAddBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(Qt::white), 16));
    quickAddBtn->setCursor(Qt::PointingHandCursor);
    connect(quickAddBtn, &QPushButton::clicked, this, &MainWindow::onQuickAddTransaction);

    m_navList = new QListWidget(sidebar);
    m_navList->setObjectName(QStringLiteral("navList"));
    m_navList->setIconSize(QSize(18, 18));
    m_navList->setSpacing(2);
    m_navList->setCursor(Qt::PointingHandCursor);
    m_navList->addItems(QStringList{
        QStringLiteral("Tableau de bord"),
        QStringLiteral("Transactions"),
        QStringLiteral("Comptes"),
        QStringLiteral("Catégories"),
        QStringLiteral("Budgets"),
        QStringLiteral("Récurrences"),
        QStringLiteral("Graphiques"),
        QStringLiteral("Bourse")
    });

    auto *balanceCard = new QFrame(sidebar);
    balanceCard->setObjectName(QStringLiteral("sidebarBalanceCard"));
    auto *balLayout = new QVBoxLayout(balanceCard);
    balLayout->setContentsMargins(12, 10, 12, 10);
    balLayout->setSpacing(2);
    auto *balTitle = new QLabel(QStringLiteral("SOLDE TOTAL"), balanceCard);
    balTitle->setObjectName(QStringLiteral("sidebarBalanceLabel"));
    m_sidebarBalanceValue = new QLabel(QStringLiteral("0 XOF"), balanceCard);
    m_sidebarBalanceValue->setObjectName(QStringLiteral("sidebarBalanceValue"));
    balLayout->addWidget(balTitle);
    balLayout->addWidget(m_sidebarBalanceValue);

    // Interrupteur switch tactile clair/sombre en bas de la barre latérale
    m_themeSwitch = new ThemeSwitch(sidebar);
    connect(m_themeSwitch, &QAbstractButton::toggled, this, [this](bool dark) {
        m_context.settings().setThemeMode(dark ? ThemeMode::Dark : ThemeMode::Light);
    });

    sideLayout->addLayout(brandRow);
    sideLayout->addWidget(quickAddBtn);
    sideLayout->addWidget(m_navList, 1);
    sideLayout->addWidget(balanceCard);
    sideLayout->addWidget(m_themeSwitch);

    m_stack = new QStackedWidget(central);
    auto *dashboard = new DashboardView(m_context, m_stack);
    connect(dashboard, &DashboardView::requestAddTransaction, this, &MainWindow::onQuickAddTransaction);
    connect(dashboard, &DashboardView::requestOpenAccounts, this, [this]() { navigateToPage(2); });
    connect(dashboard, &DashboardView::requestLoadDemo, this, &MainWindow::onLoadDemoRequested);

    m_stack->addWidget(dashboard);
    m_stack->addWidget(new TransactionView(m_context, m_stack));
    m_stack->addWidget(new AccountView(m_context, m_stack));
    m_stack->addWidget(new CategoryView(m_context, m_stack));
    m_stack->addWidget(new BudgetView(m_context, m_stack));
    m_stack->addWidget(new RecurringView(m_context, m_stack));
    m_stack->addWidget(new ChartsView(m_context, m_stack));
    m_stack->addWidget(new StockView(m_context, m_stack));

    connect(m_navList, &QListWidget::currentRowChanged, m_stack, &QStackedWidget::setCurrentIndex);
    m_navList->setCurrentRow(0);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(m_stack, 1);
    setCentralWidget(central);
}

void MainWindow::setupMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("&Fichier"));

    QAction *importExportAct = fileMenu->addAction(QStringLiteral("Importer / Exporter (CSV, JSON)..."));
    connect(importExportAct, &QAction::triggered, this, [this]() {
        ImportExportDialog dlg(m_context, this);
        dlg.exec();
    });

    QAction *pdfReportAct = fileMenu->addAction(QStringLiteral("Rapport mensuel PDF..."));
    connect(pdfReportAct, &QAction::triggered, this, [this]() {
        ReportDialog dlg(m_context, this);
        dlg.exec();
    });

    fileMenu->addSeparator();

    QAction *demoAct = fileMenu->addAction(QStringLiteral("Charger les données de démonstration"));
    connect(demoAct, &QAction::triggered, this, &MainWindow::onLoadDemoRequested);

    QAction *resetAct = fileMenu->addAction(QStringLiteral("Réinitialiser toutes les données..."));
    connect(resetAct, &QAction::triggered, this, &MainWindow::onResetRequested);

    fileMenu->addSeparator();
    QAction *quitAct = fileMenu->addAction(QStringLiteral("Quitter"));
    connect(quitAct, &QAction::triggered, this, &QWidget::close);

    QMenu *toolsMenu = menuBar()->addMenu(QStringLiteral("&Outils"));

    QAction *tagsAct = toolsMenu->addAction(QStringLiteral("Gérer les étiquettes..."));
    connect(tagsAct, &QAction::triggered, this, [this]() {
        TagManagerDialog dlg(m_context, this);
        dlg.exec();
    });

    QAction *genRecAct = toolsMenu->addAction(QStringLiteral("Générer les échéances dues"));
    connect(genRecAct, &QAction::triggered, this, [this]() {
        const int n = m_context.recurrences().generateDue(QDate::currentDate());
        QMessageBox::information(this,
                                 QStringLiteral("Échéances"),
                                 QStringLiteral("%1 échéance(s) générée(s).").arg(n));
    });

    toolsMenu->addSeparator();

    QAction *toggleThemeAct = toolsMenu->addAction(QStringLiteral("Basculer thème clair / sombre"));
    toggleThemeAct->setShortcut(QKeySequence(QStringLiteral("Ctrl+T")));
    connect(toggleThemeAct, &QAction::triggered, m_themeManager, &ThemeManager::toggle);

    QAction *settingsAct = toolsMenu->addAction(QStringLiteral("Paramètres..."));
    connect(settingsAct, &QAction::triggered, this, [this]() {
        SettingsDialog dlg(m_context, *m_themeManager, this);
        dlg.exec();
    });

    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("&Aide"));
    QAction *aboutAct = helpMenu->addAction(QStringLiteral("À propos de Ca$hfl00d"));
    connect(aboutAct, &QAction::triggered, this, [this]() {
        QMessageBox::about(
            this,
            QStringLiteral("À propos de %1").arg(AppInfo::displayName()),
            QStringLiteral("<b>%1</b> v%2<br/>Application de gestion financière personnelle en C++/Qt (SQLite).<br/>Épreuve pratique Qt — Groupe 08.")
                .arg(AppInfo::displayName(), AppInfo::version()));
    });
}

void MainWindow::onQuickAddTransaction()
{
    if (m_context.accounts().findAll().isEmpty()) {
        QMessageBox::information(
            this,
            QStringLiteral("Aucun compte"),
            QStringLiteral("Créez d'abord un compte dans l'onglet Comptes (ou chargez les données de démonstration)."));
        navigateToPage(2);
        return;
    }

    TransactionDialog dlg(m_context, Transaction(), this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    Transaction tx = dlg.result();
    if (!m_context.transactions().add(tx)) {
        QMessageBox::warning(this, QStringLiteral("Erreur"), m_context.transactions().lastError());
    }
}

void MainWindow::showBudgetAlert(int budgetId)
{
    const BudgetStatus st = m_context.budgets().status(budgetId, QDate::currentDate());
    if (st.budget.id <= 0) {
        return;
    }

    const QString msg = QStringLiteral("Budget « %1 » dépassé (%2 / %3) !")
                            .arg(st.budget.name,
                                 AppInfo::formatAmount(st.spent),
                                 AppInfo::formatAmount(st.budget.limitAmount));
    QMessageBox::warning(this, QStringLiteral("Alerte de budget"), msg);
}

void MainWindow::onResetRequested()
{
    const auto answer = QMessageBox::warning(
        this,
        QStringLiteral("Réinitialiser toutes les données"),
        QStringLiteral("Cette action supprime définitivement tous vos comptes, transactions, budgets, "
                       "étiquettes et récurrences (vos préférences d'apparence sont conservées).\n\n"
                       "Voulez-vous continuer ?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (answer != QMessageBox::Yes) {
        return;
    }

    if (!m_context.resetAllData()) {
        QMessageBox::critical(this, QStringLiteral("Erreur"), m_context.lastError());
    }
}

void MainWindow::onLoadDemoRequested()
{
    const auto answer = QMessageBox::question(
        this,
        QStringLiteral("Charger les données de démonstration"),
        QStringLiteral("Réinitialiser la base actuelle et charger le jeu de données de démonstration ?"));
    if (answer != QMessageBox::Yes) {
        return;
    }

    if (!m_context.resetAllData() || !m_context.loadDemoData()) {
        QMessageBox::critical(this, QStringLiteral("Erreur"), m_context.lastError());
    }
}

void MainWindow::updateSidebarBalance()
{
    if (m_sidebarBalanceValue != nullptr) {
        m_sidebarBalanceValue->setText(AppInfo::formatAmount(m_context.accounts().totalBalance()));
    }
}

void MainWindow::updateThemeChrome(ThemeMode mode)
{
    const bool isDark = (mode == ThemeMode::Dark);
    const QColor iconColor = isDark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#52525B"));

    const UiIcons::Kind navKinds[] = {
        UiIcons::Kind::Dashboard,
        UiIcons::Kind::Transactions,
        UiIcons::Kind::Accounts,
        UiIcons::Kind::Categories,
        UiIcons::Kind::Budgets,
        UiIcons::Kind::Recurring,
        UiIcons::Kind::Charts,
        UiIcons::Kind::Stocks
    };

    for (int i = 0; i < m_navList->count() && i < 8; ++i) {
        m_navList->item(i)->setIcon(UiIcons::icon(navKinds[i], iconColor, 18));
    }

    if (m_themeSwitch != nullptr) {
        m_themeSwitch->setDarkChecked(isDark, true);
    }
}
