/**
 * @file MainWindow.cpp
 * @brief Implémentation de la fenêtre principale Ca$hfl00d (F1-F6 + B1-B7).
 * @author Groupe 08
 */

#include "views/MainWindow.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/RecurrenceService.h"
#include "services/SettingsService.h"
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
#include "views/TransactionView.h"

#include <QAction>
#include <QHBoxLayout>
#include <QIcon>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QWidget>

MainWindow::MainWindow(AppContext &context, QWidget *parent)
    : QMainWindow(parent)
    , m_context(context)
    , m_themeManager(new ThemeManager(context.settings(), this))
{
    setWindowTitle(QStringLiteral("%1 — Gestion financière personnelle")
                       .arg(AppInfo::displayName()));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon.png")));
    resize(1160, 740);
    setMinimumSize(900, 580);

    // Application immédiate du thème persisté (clair ou sombre)
    m_themeManager->apply(m_context.settings().themeMode());

    setupNavigation();
    setupMenus();

    connect(&m_context.budgets(), &BudgetService::budgetExceeded,
            this, &MainWindow::showBudgetAlert);
    connect(&m_context.accounts(), &AccountService::accountsChanged,
            this, &MainWindow::updateStatusBar);
    connect(&m_context, &AppContext::dataReset,
            this, &MainWindow::updateStatusBar);
    connect(&m_context.recurrences(), &RecurrenceService::transactionsGenerated,
            this, [this](int count) {
                statusBar()->showMessage(
                    QStringLiteral("%1 transaction(s) récurrente(s) générée(s).").arg(count), 6000);
            });

    updateStatusBar();
}

void MainWindow::setupNavigation()
{
    auto *central = new QWidget(this);
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_navList = new QListWidget(central);
    m_navList->setObjectName(QStringLiteral("navList"));
    m_navList->setFixedWidth(190);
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

    m_stack = new QStackedWidget(central);
    m_stack->addWidget(new DashboardView(m_context, m_stack));
    m_stack->addWidget(new TransactionView(m_context, m_stack));
    m_stack->addWidget(new AccountView(m_context, m_stack));
    m_stack->addWidget(new CategoryView(m_context, m_stack));
    m_stack->addWidget(new BudgetView(m_context, m_stack));
    m_stack->addWidget(new RecurringView(m_context, m_stack));
    m_stack->addWidget(new ChartsView(m_context, m_stack));
    m_stack->addWidget(new StockView(m_context, m_stack));

    connect(m_navList, &QListWidget::currentRowChanged, m_stack, &QStackedWidget::setCurrentIndex);
    m_navList->setCurrentRow(0);

    layout->addWidget(m_navList);
    layout->addWidget(m_stack, 1);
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

void MainWindow::updateStatusBar()
{
    statusBar()->showMessage(
        QStringLiteral("Solde consolidé : %1")
            .arg(AppInfo::formatAmount(m_context.accounts().totalBalance())));
}
