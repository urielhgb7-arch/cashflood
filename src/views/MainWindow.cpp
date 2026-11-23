/**
 * @file MainWindow.cpp
 * @brief Implémentation de la fenêtre principale Ca$hfl00d avec sidebar fintech et bascule thème en 1 clic.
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
    setWindowTitle(QStringLiteral("%1 — Gestion financière personnelle")
                       .arg(AppInfo::displayName()));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon.png")));
    resize(1240, 780);
    setMinimumSize(980, 620);

    // Application immédiate du thème persisté (clair ou sombre)
    const ThemeMode initialMode = m_context.settings().themeMode();
    m_themeManager->apply(initialMode);

    setupNavigation();
    setupMenus();
    updateThemeChrome(initialMode);

    connect(&m_context.settings(), &SettingsService::themeModeChanged,
            this, &MainWindow::updateThemeChrome);
    connect(&m_context.budgets(), &BudgetService::budgetExceeded,
            this, &MainWindow::showBudgetAlert);
    connect(&m_context.accounts(), &AccountService::accountsChanged,
            this, &MainWindow::updateStatusAndBalance);
    connect(&m_context, &AppContext::dataReset,
            this, &MainWindow::updateStatusAndBalance);
    connect(&m_context.recurrences(), &RecurrenceService::transactionsGenerated,
            this, [this](int count) {
                statusBar()->showMessage(
                    QStringLiteral("%1 transaction(s) récurrente(s) générée(s).").arg(count), 6000);
            });

    updateStatusAndBalance();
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

    // --- Barre latérale structurée (logo, CTA rapide, navigation icônée, solde, toggle thème) ---
    auto *sidebar = new QFrame(central);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(238);

    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(12, 16, 12, 14);
    sideLayout->setSpacing(12);

    // En-tête de marque (icône + titre + sous-titre)
    auto *brandRow = new QHBoxLayout();
    brandRow->setContentsMargins(6, 0, 6, 4);
    brandRow->setSpacing(10);

    auto *logoLabel = new QLabel(sidebar);
    logoLabel->setPixmap(QPixmap(QStringLiteral(":/icons/app_icon.png"))
                             .scaled(34, 34, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoLabel->setFixedSize(34, 34);
    logoLabel->setStyleSheet(QStringLiteral("background: transparent;"));

    auto *brandTextCol = new QVBoxLayout();
    brandTextCol->setContentsMargins(0, 0, 0, 0);
    brandTextCol->setSpacing(1);
    auto *brandTitle = new QLabel(AppInfo::displayName(), sidebar);
    brandTitle->setObjectName(QStringLiteral("brandTitle"));
    auto *brandSub = new QLabel(QStringLiteral("Finances personnelles"), sidebar);
    brandSub->setObjectName(QStringLiteral("brandSubtitle"));
    brandTextCol->addWidget(brandTitle);
    brandTextCol->addWidget(brandSub);

    brandRow->addWidget(logoLabel);
    brandRow->addLayout(brandTextCol, 1);

    // Bouton d'action rapide accessible depuis n'importe quel écran
    auto *quickAddBtn = new QPushButton(QStringLiteral("  Nouvelle transaction"), sidebar);
    quickAddBtn->setProperty("primary", true);
    quickAddBtn->setIcon(UiIcons::icon(UiIcons::Kind::Plus, QColor(Qt::white), 16));
    quickAddBtn->setCursor(Qt::PointingHandCursor);
    connect(quickAddBtn, &QPushButton::clicked, this, &MainWindow::onQuickAddTransaction);

    // Liste de navigation principale (8 écrans)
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

    // Carte récapitulative du solde consolidé toujours visible
    auto *balanceCard = new QFrame(sidebar);
    balanceCard->setObjectName(QStringLiteral("sidebarBalanceCard"));
    auto *balLayout = new QVBoxLayout(balanceCard);
    balLayout->setContentsMargins(12, 10, 12, 10);
    balLayout->setSpacing(2);
    auto *balTitle = new QLabel(QStringLiteral("SOLDE CONSOLIDÉ"), balanceCard);
    balTitle->setObjectName(QStringLiteral("sidebarBalanceLabel"));
    m_sidebarBalanceValue = new QLabel(QStringLiteral("0 XOF"), balanceCard);
    m_sidebarBalanceValue->setObjectName(QStringLiteral("sidebarBalanceValue"));
    balLayout->addWidget(balTitle);
    balLayout->addWidget(m_sidebarBalanceValue);

    // Bouton de bascule instantanée Mode sombre / Mode clair en bas de la barre latérale
    m_themeToggleBtn = new QPushButton(sidebar);
    m_themeToggleBtn->setObjectName(QStringLiteral("themeToggleBtn"));
    m_themeToggleBtn->setIconSize(QSize(18, 18));
    m_themeToggleBtn->setCursor(Qt::PointingHandCursor);
    connect(m_themeToggleBtn, &QPushButton::clicked, m_themeManager, &ThemeManager::toggle);

    sideLayout->addLayout(brandRow);
    sideLayout->addWidget(quickAddBtn);
    sideLayout->addWidget(m_navList, 1);
    sideLayout->addWidget(balanceCard);
    sideLayout->addWidget(m_themeToggleBtn);

    // --- Pile de vues principales ---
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
        statusBar()->showMessage(QStringLiteral("%1 échéance(s) générée(s).").arg(n), 5000);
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
    statusBar()->showMessage(msg, 8000);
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
        return;
    }
    statusBar()->showMessage(QStringLiteral("Toutes les données ont été réinitialisées."), 5000);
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
        return;
    }
    statusBar()->showMessage(QStringLiteral("Données de démonstration chargées."), 5000);
}

void MainWindow::updateStatusAndBalance()
{
    const QString formatted = AppInfo::formatAmount(m_context.accounts().totalBalance());
    if (m_sidebarBalanceValue != nullptr) {
        m_sidebarBalanceValue->setText(formatted);
    }
    const int accCount = m_context.accounts().findAll().size();
    statusBar()->showMessage(
        QStringLiteral("%1 compte(s) · Solde consolidé : %2").arg(accCount).arg(formatted));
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

    if (m_themeToggleBtn != nullptr) {
        if (isDark) {
            m_themeToggleBtn->setText(QStringLiteral("  Passer en mode clair"));
            m_themeToggleBtn->setIcon(UiIcons::icon(UiIcons::Kind::Sun, QColor(QStringLiteral("#FBBF24")), 18));
        } else {
            m_themeToggleBtn->setText(QStringLiteral("  Passer en mode sombre"));
            m_themeToggleBtn->setIcon(UiIcons::icon(UiIcons::Kind::Moon, QColor(QStringLiteral("#334155")), 18));
        }
    }
}
