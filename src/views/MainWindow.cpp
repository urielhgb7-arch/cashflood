/**
 * @file MainWindow.cpp
 * @brief Implémentation de MainWindow : Dock macOS, fond grainé, Option A Lune, Ctrl+K, Mode Discret.
 * @author Groupe 08
 */

#include "views/MainWindow.h"

#include "services/AccountService.h"
#include "services/AppContext.h"
#include "services/BudgetService.h"
#include "services/DebtService.h"
#include "services/RecurrenceService.h"
#include "services/SettingsService.h"
#include "services/StatisticsService.h"
#include "services/TransactionService.h"
#include "utils/AppInfo.h"
#include "views/AccountView.h"
#include "views/BudgetView.h"
#include "views/CategoryView.h"
#include "views/ChartsView.h"
#include "views/CommandPaletteDialog.h"
#include "views/DashboardView.h"
#include "views/DebtView.h"
#include "views/DocumentExportDialog.h"
#include "views/FloatingThemeButton.h"
#include "views/ImportExportDialog.h"
#include "views/MacDockWidget.h"
#include "views/MediaPlayerWidget.h"
#include "views/PinLockDialog.h"
#include "views/RecurringView.h"
#include "views/ReportDialog.h"
#include "views/SettingsDialog.h"
#include "views/SettingsView.h"
#include "views/SimulatorWindow.h"
#include "views/StockView.h"
#include "views/TagManagerDialog.h"
#include "views/ThemeManager.h"
#include "views/TransactionDialog.h"
#include "views/TransactionView.h"
#include "views/TransferDialog.h"
#include "views/UiIcons.h"
#include "views/VideoPipOverlay.h"

#include <QAction>
#include <QEasingCurve>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QResizeEvent>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>
#include <QVariantAnimation>
#include <QWidget>
#include <QWidgetAction>

#include <cmath>

namespace {

/**
 * @brief Overlay temporaire d'onde circulaire pour la transition clair / sombre.
 */
class ThemeTransitionOverlay : public QWidget
{
public:
    ThemeTransitionOverlay(const QPixmap &oldSnapshot,
                           const QPoint &origin,
                           QWidget *parent)
        : QWidget(parent)
        , m_snapshot(oldSnapshot)
        , m_origin(origin)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setGeometry(parent->rect());
        show();
        raise();

        const qreal w = width();
        const qreal h = height();
        const qreal d1 = std::hypot(qreal(origin.x()), qreal(origin.y()));
        const qreal d2 = std::hypot(w - origin.x(), qreal(origin.y()));
        const qreal d3 = std::hypot(qreal(origin.x()), h - origin.y());
        const qreal d4 = std::hypot(w - origin.x(), h - origin.y());
        const qreal maxRadius = qMax(qMax(d1, d2), qMax(d3, d4));

        auto *anim = new QVariantAnimation(this);
        anim->setDuration(420);
        anim->setStartValue(0.0);
        anim->setEndValue(maxRadius);
        anim->setEasingCurve(QEasingCurve::OutCubic);
        connect(anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            m_radius = v.toReal();
            update();
        });
        connect(anim, &QVariantAnimation::finished, this, &QObject::deleteLater);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        QPainterPath outer;
        outer.addRect(rect());
        QPainterPath hole;
        hole.addEllipse(QPointF(m_origin), m_radius, m_radius);

        p.setClipPath(outer.subtracted(hole));
        p.drawPixmap(0, 0, m_snapshot);
    }

private:
    QPixmap m_snapshot;
    QPoint m_origin;
    qreal m_radius = 0.0;
};

/**
 * @brief Overlay doux de glissement directionnel lors du changement de page depuis le Dock.
 */
class PageSlideOverlay : public QWidget
{
public:
    PageSlideOverlay(const QPixmap &oldShot, const QRect &area, int direction, QWidget *parent)
        : QWidget(parent)
        , m_oldShot(oldShot)
        , m_direction(direction)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setGeometry(area);
        show();
        raise();

        auto *anim = new QVariantAnimation(this);
        anim->setDuration(220);
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->setEasingCurve(QEasingCurve::OutCubic);
        connect(anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            m_progress = v.toReal();
            update();
        });
        connect(anim, &QVariantAnimation::finished, this, &QObject::deleteLater);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)
        QPainter p(this);
        p.setOpacity(1.0 - m_progress);
        const qreal dx = -m_direction * 32.0 * m_progress;
        p.drawPixmap(QPointF(dx, 0.0), m_oldShot);
    }

private:
    QPixmap m_oldShot;
    int m_direction = 1;
    qreal m_progress = 0.0;
};

const QStringList &routeTitles()
{
    static const QStringList titles = {
        QStringLiteral("Tableau de bord"),
        QStringLiteral("Opérations"),
        QStringLiteral("Comptes"),
        QStringLiteral("Catégories"),
        QStringLiteral("Budgets & Tirelires"),
        QStringLiteral("Échéances & Abonnements"),
        QStringLiteral("Dettes & Optimiseur"),
        QStringLiteral("Analyses, Heatmap & Flux"),
        QStringLiteral("Bourse, BRVM & Crypto"),
        QStringLiteral("Paramètres & Apparence")
    };
    return titles;
}

} // namespace

MainWindow::MainWindow(AppContext &context, QWidget *parent)
    : QMainWindow(parent)
    , m_context(context)
    , m_themeManager(new ThemeManager(context.settings(), this))
{
    setWindowTitle(AppInfo::displayName());
    setWindowIcon(AppInfo::appIcon());
    resize(1380, 860);
    setMinimumSize(1100, 680);

    const ThemeMode initialMode = m_context.settings().themeMode();
    m_themeManager->apply(initialMode);

    setupLayout();
    setupSystemTray();
    updateThemeChrome(initialMode);

    menuBar()->hide();
    statusBar()->hide();

    auto *themeShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+T")), this);
    connect(themeShortcut, &QShortcut::activated, this, &MainWindow::onToggleThemeAnimated);

    auto *cmdShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+K")), this);
    connect(cmdShortcut, &QShortcut::activated, this, &MainWindow::openCommandPalette);

    auto *privShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+H")), this);
    connect(privShortcut, &QShortcut::activated, this, &MainWindow::togglePrivacyMode);

    auto *helpShortcut = new QShortcut(QKeySequence(QStringLiteral("F1")), this);
    connect(helpShortcut, &QShortcut::activated, this, [this]() {
        QMessageBox::information(
            this,
            QStringLiteral("Consignes & Raccourcis Ca$hfl00d"),
            QStringLiteral("<b>Socle & Fonctionnalités disponibles :</b><br/>"
                           "- <b>F1 à F6</b> : Transactions, Comptes, Catégories (Règles Glisser-Déposer), Budgets/Tirelires, Filtres & Réinitialisation.<br/>"
                           "- <b>Bonus</b> : Thème 60/30/10 Volt Chartreuse, Heatmap GitHub exacte, Flux Sankey, Calendrier Année/Mois/Semaine/Jour, Pôle Crypto & BRVM, Simulateur, Dettes Optimiseur, PDF & Audio/Vidéo détachable.<br/><br/>"
                           "<b>Raccourcis clavier :</b><br/>"
                           "- <code>Ctrl+K</code> : Recherche visuelle & Saisie express (-4500 transport)<br/>"
                           "- <code>Ctrl+H</code> : Mode Discret (masquer les soldes)<br/>"
                           "- <code>Ctrl+T</code> : Basculer thème Clair / Sombre<br/>"
                           "- <code>F1</code> : Afficher ces consignes"));
    });

    connect(&m_context.settings(), &SettingsService::themeModeChanged,
            this, &MainWindow::updateThemeChrome);
    connect(&m_context.settings(), &SettingsService::themePresetChanged,
            this, [this]() { updateThemeChrome(m_themeManager->currentMode()); });
    connect(&m_context.settings(), &SettingsService::grainLevelChanged,
            this, [this]() { update(); });
    connect(&m_context.settings(), &SettingsService::privacyModeChanged,
            this, [this]() { updateTopBalance(); });
    connect(&m_context.budgets(), &BudgetService::budgetExceeded,
            this, &MainWindow::showBudgetAlert);
    connect(&m_context.budgets(), &BudgetService::budgetsChanged,
            this, &MainWindow::updateDockBadges);
    connect(&m_context.debts(), &DebtService::debtsChanged,
            this, &MainWindow::updateDockBadges);
    connect(&m_context.accounts(), &AccountService::accountsChanged,
            this, &MainWindow::updateTopBalance);
    connect(&m_context, &AppContext::dataReset,
            this, [this]() {
                updateTopBalance();
                updateDockBadges();
            });
    connect(&m_context, &AppContext::notificationRequested,
            this, &MainWindow::notifyDesktop);

    updateTopBalance();
    updateDockBadges();
    positionOverlays();
    QTimer::singleShot(0, this, &MainWindow::positionOverlays);
    QTimer::singleShot(1800, this, &MainWindow::checkStartupInsights);
}

MainWindow::~MainWindow()
{
    if (m_videoPip != nullptr && m_videoPip->parent() == nullptr) {
        delete m_videoPip;
        m_videoPip = nullptr;
    }
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    const bool dark = (m_themeManager != nullptr && m_themeManager->currentMode() == ThemeMode::Dark);
    p.drawTiledPixmap(rect(), ThemeManager::grainTile(dark, m_context.settings().grainLevel()));
}

void MainWindow::navigateToPage(int index)
{
    if (m_stack == nullptr || index < 0 || index >= m_stack->count()) {
        return;
    }
    const int prevIndex = m_stack->currentIndex();
    if (prevIndex != index) {
        const QPixmap oldShot = m_stack->grab();
        const int dir = (index >= prevIndex) ? 1 : -1;
        m_stack->setCurrentIndex(index);
        new PageSlideOverlay(oldShot, m_stack->geometry(), dir, centralWidget());
    }
    if (m_dock != nullptr) {
        m_dock->setActivePage(index);
        m_dock->raise();
    }
    if (m_routeTitle != nullptr && index < routeTitles().size()) {
        m_routeTitle->setText(routeTitles().at(index));
    }
    positionOverlays();
}

void MainWindow::openSimulator()
{
    if (m_simulatorWindow == nullptr) {
        m_simulatorWindow = new SimulatorWindow(m_context, this);
    }
    m_simulatorWindow->show();
    m_simulatorWindow->raise();
    m_simulatorWindow->activateWindow();
}

void MainWindow::openCommandPalette()
{
    CommandPaletteDialog dlg(m_context, this);
    connect(&dlg, &CommandPaletteDialog::navigateRequested, this, &MainWindow::navigateToPage);
    connect(&dlg, &CommandPaletteDialog::openSimulatorRequested, this, &MainWindow::openSimulator);
    connect(&dlg, &CommandPaletteDialog::togglePrivacyRequested, this, &MainWindow::togglePrivacyMode);
    connect(&dlg, &CommandPaletteDialog::toggleThemeRequested, this, &MainWindow::onToggleThemeAnimated);
    connect(&dlg, &CommandPaletteDialog::resetDataRequested, this, &MainWindow::onResetRequested);
    connect(&dlg, &CommandPaletteDialog::openDangerZoneRequested, this, &MainWindow::openDangerZone);
    connect(&dlg, &CommandPaletteDialog::focusSymbolRequested, this, [this](const QString &sym) {
        if (m_stockView != nullptr) {
            m_stockView->focusSymbol(sym);
        }
        navigateToPage(8);
    });
    dlg.exec();
}

void MainWindow::openExportCenter()
{
    DocumentExportDialog dlg(m_context, this);
    dlg.exec();
}

/**
 * @brief Ouvre la page Paramètres et focalise la Zone de danger.
 */
void MainWindow::openDangerZone()
{
    navigateToPage(9);
    if (m_settingsView != nullptr) {
        m_settingsView->focusDangerZone();
    }
}

void MainWindow::togglePrivacyMode()
{
    const bool next = !m_context.settings().privacyModeEnabled();
    m_context.settings().setPrivacyModeEnabled(next);
    updateThemeChrome(m_themeManager->currentMode());
}

void MainWindow::toggleMediaDock()
{
    if (m_mediaPlayer == nullptr) {
        return;
    }
    m_mediaPlayer->setVisible(!m_mediaPlayer->isVisible());
    positionOverlays();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    positionOverlays();
}

void MainWindow::setupLayout()
{
    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralCanvas"));
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Barre superieure epuree (58 px) : sans onglets entasses
    auto *topBar = new QFrame(central);
    topBar->setObjectName(QStringLiteral("topBar"));
    topBar->setFixedHeight(58);

    auto *barLayout = new QHBoxLayout(topBar);
    barLayout->setContentsMargins(18, 9, 18, 9);
    barLayout->setSpacing(10);

    auto *logoLabel = new QLabel(topBar);
    logoLabel->setPixmap(QPixmap(QStringLiteral(":/icons/app_icon.png"))
                             .scaled(30, 30, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoLabel->setFixedSize(30, 30);
    logoLabel->setStyleSheet(QStringLiteral("background: transparent;"));

    auto *brandTitle = new QLabel(AppInfo::displayName(), topBar);
    brandTitle->setObjectName(QStringLiteral("brandTitle"));

    auto *sepLabel = new QLabel(QStringLiteral("/"), topBar);
    sepLabel->setProperty("muted", true);

    m_routeTitle = new QLabel(routeTitles().first(), topBar);
    m_routeTitle->setObjectName(QStringLiteral("routeTitle"));

    auto *cmdTriggerBtn = new QPushButton(QStringLiteral("Recherche rapide ou commande...   Ctrl+K"), topBar);
    cmdTriggerBtn->setObjectName(QStringLiteral("cmdTriggerBtn"));
    cmdTriggerBtn->setMinimumWidth(250);
    cmdTriggerBtn->setFixedHeight(38);
    cmdTriggerBtn->setCursor(Qt::PointingHandCursor);
    cmdTriggerBtn->setToolTip(QStringLiteral("Ouvrir la palette de commandes (Ctrl+K)"));
    connect(cmdTriggerBtn, &QPushButton::clicked, this, &MainWindow::openCommandPalette);

    barLayout->addWidget(logoLabel);
    barLayout->addWidget(brandTitle);
    barLayout->addWidget(sepLabel);
    barLayout->addWidget(m_routeTitle);
    barLayout->addSpacing(8);
    barLayout->addWidget(cmdTriggerBtn);
    barLayout->addStretch(1);

    m_balancePill = new QLabel(QStringLiteral("0 XOF"), topBar);
    m_balancePill->setObjectName(QStringLiteral("balancePill"));
    m_balancePill->setFixedHeight(38);
    m_balancePill->setAlignment(Qt::AlignCenter);
    m_balancePill->setToolTip(QStringLiteral("Solde total consolidé"));

    m_privacyBtn = new QPushButton(topBar);
    m_privacyBtn->setFixedSize(38, 38);
    m_privacyBtn->setCursor(Qt::PointingHandCursor);
    m_privacyBtn->setToolTip(QStringLiteral("Mode discret : masquer / afficher les montants (Ctrl+H)"));
    connect(m_privacyBtn, &QPushButton::clicked, this, &MainWindow::togglePrivacyMode);

    auto *transferBtn = new QPushButton(QStringLiteral("Transférer"), topBar);
    transferBtn->setFixedHeight(38);
    transferBtn->setIcon(UiIcons::icon(UiIcons::Kind::Transfer, QColor(QStringLiteral("#2563EB")), 15));
    transferBtn->setCursor(Qt::PointingHandCursor);
    transferBtn->setToolTip(QStringLiteral("Transférer de l'argent entre vos comptes (manuel ou automatique)"));

    auto *quickAddBtn = new QPushButton(QStringLiteral("+ Ajouter"), topBar);
    quickAddBtn->setProperty("primary", true);
    quickAddBtn->setFixedHeight(38);
    quickAddBtn->setCursor(Qt::PointingHandCursor);
    quickAddBtn->setToolTip(QStringLiteral("Ajouter une transaction"));

    m_toolsBtn = new QPushButton(QStringLiteral("Outils"), topBar);
    m_toolsBtn->setObjectName(QStringLiteral("toolsBtn"));
    m_toolsBtn->setFixedHeight(38);
    m_toolsBtn->setIconSize(QSize(15, 15));
    m_toolsBtn->setCursor(Qt::PointingHandCursor);
    m_toolsBtn->setToolTip(QStringLiteral("Menu outils : simulateur, exports PDF/CSV, sécurité et réglages"));
    setupToolsMenu(m_toolsBtn);

    // Option A : bouton lune/soleil 38x38 aligne dans la rangee d'actions
    m_floatingThemeBtn = new FloatingThemeButton(topBar);
    connect(m_floatingThemeBtn, &QAbstractButton::clicked,
            this, &MainWindow::onToggleThemeAnimated);

    barLayout->addWidget(m_balancePill);
    barLayout->addWidget(m_privacyBtn);
    barLayout->addWidget(transferBtn);
    barLayout->addWidget(quickAddBtn);
    barLayout->addWidget(m_toolsBtn);
    barLayout->addWidget(m_floatingThemeBtn);

    m_stack = new QStackedWidget(central);
    m_stack->setObjectName(QStringLiteral("pageStack"));

    auto *dashboard = new DashboardView(m_context, m_stack);
    connect(dashboard, &DashboardView::requestAddTransaction, this, &MainWindow::onQuickAddTransaction);
    connect(dashboard, &DashboardView::requestOpenAccounts, this, [this]() { navigateToPage(2); });
    connect(dashboard, &DashboardView::requestLoadDemo, this, &MainWindow::onLoadDemoRequested);

    m_stockView = new StockView(m_context, m_stack);
    connect(m_stockView, &StockView::openSimulatorRequested, this, &MainWindow::openSimulator);

    m_settingsView = new SettingsView(m_context, *m_themeManager, m_stack);

    m_stack->addWidget(dashboard);
    m_stack->addWidget(new TransactionView(m_context, m_stack));
    m_stack->addWidget(new AccountView(m_context, m_stack));
    m_stack->addWidget(new CategoryView(m_context, m_stack));
    m_stack->addWidget(new BudgetView(m_context, m_stack));
    m_stack->addWidget(new RecurringView(m_context, m_stack));
    m_stack->addWidget(new DebtView(m_context, m_stack));
    m_stack->addWidget(new ChartsView(m_context, m_stack));
    m_stack->addWidget(m_stockView);
    m_stack->addWidget(m_settingsView);

    // Lecteur media en bas (pliable depuis le Dock) + Espace bas reserve au Dock macOS
    m_videoPip = new VideoPipOverlay(this);
    m_mediaPlayer = new MediaPlayerWidget(central);
    m_mediaPlayer->setSettingsService(&m_context.settings());
    m_mediaPlayer->setVideoPipOverlay(m_videoPip);
    m_mediaPlayer->setVisible(false);

    auto *dockSpacer = new QWidget(central);
    dockSpacer->setFixedHeight(82);
    dockSpacer->setStyleSheet(QStringLiteral("background: transparent;"));

    rootLayout->addWidget(topBar);
    rootLayout->addWidget(m_stack, 1);
    rootLayout->addWidget(dockSpacer);
    rootLayout->addWidget(m_mediaPlayer);
    setCentralWidget(central);

    // Dock macOS flottant
    m_dock = new MacDockWidget(this);
    m_dock->addPageItem(QStringLiteral("Accueil"), QStringLiteral("Tableau de bord"), UiIcons::Kind::Dashboard, 0);
    m_dock->addPageItem(QStringLiteral("Opérations"), QStringLiteral("Transactions"), UiIcons::Kind::Transactions, 1);
    m_dock->addPageItem(QStringLiteral("Comptes"), QStringLiteral("Comptes bancaires"), UiIcons::Kind::Accounts, 2);
    m_dock->addPageItem(QStringLiteral("Catégories"), QStringLiteral("Catégories"), UiIcons::Kind::Categories, 3);
    m_dock->addPageItem(QStringLiteral("Budgets"), QStringLiteral("Budgets & Tirelires"), UiIcons::Kind::Budgets, 4);
    m_dock->addPageItem(QStringLiteral("Échéances"), QStringLiteral("Récurrences & Abonnements"), UiIcons::Kind::Recurring, 5);
    m_dock->addPageItem(QStringLiteral("Dettes"), QStringLiteral("Dettes & Optimiseur"), UiIcons::Kind::Debts, 6);
    m_dock->addPageItem(QStringLiteral("Analyses"), QStringLiteral("Graphiques, Heatmap & Flux"), UiIcons::Kind::Charts, 7);
    m_dock->addPageItem(QStringLiteral("Bourse / Crypto"), QStringLiteral("BRVM, Actions & Pôle Crypto"), UiIcons::Kind::Stocks, 8);
    m_dock->addPageItem(QStringLiteral("Paramètres"), QStringLiteral("Thèmes visuels, Devise & Sécurité"), UiIcons::Kind::Settings, 9);
    m_dock->addDivider();
    m_dock->addUtilityItem(QStringLiteral("Exports PDF / CSV"), QStringLiteral("Générer états PDF, CSV ou JSON"), UiIcons::Kind::Document, QStringLiteral("export"));
    m_dock->addUtilityItem(QStringLiteral("Simulateur"), QStringLiteral("Simulateur Trading & Paiement"), UiIcons::Kind::Simulator, QStringLiteral("sim"));
    m_dock->addUtilityItem(QStringLiteral("Lecteur Média"), QStringLiteral("Afficher / Masquer Audio & Vidéo"), UiIcons::Kind::Video, QStringLiteral("media"));
    m_dock->addUtilityItem(QStringLiteral("Palette Ctrl+K"), QStringLiteral("Commandes rapides"), UiIcons::Kind::Search, QStringLiteral("cmd"));

    connect(m_dock, &MacDockWidget::pageSelected, this, &MainWindow::navigateToPage);
    connect(m_dock, &MacDockWidget::utilityTriggered, this, [this](const QString &key) {
        if (key == QStringLiteral("export")) {
            openExportCenter();
        } else if (key == QStringLiteral("sim")) {
            openSimulator();
        } else if (key == QStringLiteral("media")) {
            toggleMediaDock();
        } else if (key == QStringLiteral("cmd")) {
            openCommandPalette();
        }
    });
    connect(transferBtn, &QPushButton::clicked, this, &MainWindow::onQuickTransfer);
    connect(quickAddBtn, &QPushButton::clicked, this, &MainWindow::onQuickAddTransaction);

    m_dock->raise();
    m_videoPip->raise();
}

void MainWindow::setupToolsMenu(QPushButton *toolsBtn)
{
    auto *menu = new QMenu(toolsBtn);
    menu->setToolTipsVisible(true);
    m_toolsActions.clear();
    m_dangerMenuButtons.clear();

    auto makeAction = [this, menu](const QString &text, UiIcons::Kind kind) {
        QAction *act = menu->addAction(text);
        m_toolsActions.append(qMakePair(act, kind));
        return act;
    };

    auto makeDangerAction = [this, menu](const QString &text, UiIcons::Kind kind, auto slotFn) {
        auto *btn = new QPushButton(text, menu);
        btn->setObjectName(QStringLiteral("dangerMenuItem"));
        btn->setFlat(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIconSize(QSize(15, 15));
        auto *wa = new QWidgetAction(menu);
        wa->setDefaultWidget(btn);
        menu->addAction(wa);
        m_dangerMenuButtons.append(qMakePair(btn, kind));
        connect(btn, &QPushButton::clicked, this, [this, menu, slotFn]() {
            menu->close();
            (this->*slotFn)();
        });
    };

    QAction *transferAct = makeAction(QStringLiteral("Virement / Transfert entre comptes..."), UiIcons::Kind::Transfer);
    connect(transferAct, &QAction::triggered, this, &MainWindow::onQuickTransfer);

    QAction *simAct = makeAction(QStringLiteral("Simulateur Trading et Paiement..."), UiIcons::Kind::Simulator);
    connect(simAct, &QAction::triggered, this, &MainWindow::openSimulator);

    QAction *cmdAct = makeAction(QStringLiteral("Palette de commandes (Ctrl+K)"), UiIcons::Kind::Search);
    connect(cmdAct, &QAction::triggered, this, &MainWindow::openCommandPalette);

    QAction *mediaAct = makeAction(QStringLiteral("Afficher / Masquer le lecteur Média"), UiIcons::Kind::Video);
    connect(mediaAct, &QAction::triggered, this, &MainWindow::toggleMediaDock);

    menu->addSeparator();

    QAction *exportCenterAct = makeAction(QStringLiteral("Centre d'exports (PDF, CSV, JSON)..."), UiIcons::Kind::Document);
    connect(exportCenterAct, &QAction::triggered, this, &MainWindow::openExportCenter);

    QAction *importExportAct = makeAction(QStringLiteral("Importer / Exporter (CSV, JSON)..."), UiIcons::Kind::Folder);
    connect(importExportAct, &QAction::triggered, this, [this]() {
        ImportExportDialog dlg(m_context, this);
        dlg.exec();
    });

    QAction *pdfReportAct = makeAction(QStringLiteral("Rapport mensuel PDF..."), UiIcons::Kind::Document);
    connect(pdfReportAct, &QAction::triggered, this, [this]() {
        ReportDialog dlg(m_context, this);
        dlg.exec();
    });

    menu->addSeparator();

    QAction *tagsAct = makeAction(QStringLiteral("Gérer les étiquettes..."), UiIcons::Kind::Categories);
    connect(tagsAct, &QAction::triggered, this, [this]() {
        TagManagerDialog dlg(m_context, this);
        dlg.exec();
    });

    QAction *genRecAct = makeAction(QStringLiteral("Générer les échéances dues"), UiIcons::Kind::Recurring);
    connect(genRecAct, &QAction::triggered, this, [this]() {
        const int n = m_context.recurrences().generateDue(QDate::currentDate());
        notifyDesktop(QStringLiteral("Échéances récurrentes"),
                      QStringLiteral("%1 opération(s) générée(s) automatiquement.").arg(n));
        QMessageBox::information(this,
                                 QStringLiteral("Échéances"),
                                 QStringLiteral("%1 échéance(s) générée(s).").arg(n));
    });

    QAction *pinAct = makeAction(QStringLiteral("Verrouillage PIN local..."), UiIcons::Kind::Lock);
    connect(pinAct, &QAction::triggered, this, [this]() {
        PinLockDialog dlg(m_context.settings(), PinLockDialog::Mode::Configure, this);
        dlg.exec();
    });

    menu->addSeparator();

    QAction *demoAct = makeAction(QStringLiteral("Charger les données de démonstration"), UiIcons::Kind::Stocks);
    connect(demoAct, &QAction::triggered, this, &MainWindow::onLoadDemoRequested);

    makeDangerAction(QStringLiteral("Réinitialiser toutes les données..."),
                     UiIcons::Kind::Trash,
                     &MainWindow::onResetRequested);
    makeDangerAction(QStringLiteral("Zone de danger..."),
                     UiIcons::Kind::Lock,
                     &MainWindow::openDangerZone);

    menu->addSeparator();

    QAction *settingsAct = makeAction(QStringLiteral("Paramètres & Thèmes..."), UiIcons::Kind::Settings);
    connect(settingsAct, &QAction::triggered, this, [this]() {
        navigateToPage(9);
    });

    QAction *aboutAct = makeAction(QStringLiteral("À propos de Ca$hfl00d"), UiIcons::Kind::Dashboard);
    connect(aboutAct, &QAction::triggered, this, [this]() {
        QMessageBox::about(
            this,
            QStringLiteral("À propos de %1").arg(AppInfo::displayName()),
            QStringLiteral("<b>%1</b> v%2<br/>Gestion financière personnelle en C++/Qt (SQLite).<br/>Épreuve pratique Qt - Groupe 08.")
                .arg(AppInfo::displayName(), AppInfo::version()));
    });

    QAction *guideAct = makeAction(QStringLiteral("Guide && Consignes (F1)..."), UiIcons::Kind::Calendar);
    connect(guideAct, &QAction::triggered, this, [this]() {
        QMessageBox::information(
            this,
            QStringLiteral("Consignes & Raccourcis Ca$hfl00d"),
            QStringLiteral("<b>Socle & Fonctionnalités disponibles :</b><br/>"
                           "- <b>F1 à F6</b> : Transactions, Comptes, Catégories (Règles Glisser-Déposer), Budgets/Tirelires, Filtres & Réinitialisation.<br/>"
                           "- <b>Bonus</b> : Thème 60/30/10 Volt Chartreuse, Heatmap GitHub exacte, Flux Sankey, Calendrier Année/Mois/Semaine/Jour, Pôle Crypto & BRVM, Simulateur, Dettes Optimiseur, PDF & Audio/Vidéo détachable.<br/><br/>"
                           "<b>Raccourcis clavier :</b><br/>"
                           "- <code>Ctrl+K</code> : Recherche visuelle & Saisie express (-4500 transport)<br/>"
                           "- <code>Ctrl+H</code> : Mode Discret (masquer les soldes)<br/>"
                           "- <code>Ctrl+T</code> : Basculer thème Clair / Sombre"));
    });

    menu->addSeparator();
    QAction *quitAct = makeAction(QStringLiteral("Quitter"), UiIcons::Kind::Close);
    connect(quitAct, &QAction::triggered, this, &QWidget::close);

    toolsBtn->setMenu(menu);
}

void MainWindow::refreshToolsMenuIcons(bool isDark)
{
    const QColor iconColor = isDark ? QColor(QStringLiteral("#F3F5EE")) : QColor(QStringLiteral("#11130C"));
    if (m_toolsBtn != nullptr) {
        m_toolsBtn->setIcon(UiIcons::icon(UiIcons::Kind::Settings, iconColor, 15));
    }
    for (const auto &entry : m_toolsActions) {
        if (entry.first != nullptr) {
            entry.first->setIcon(UiIcons::icon(entry.second, iconColor, 15));
        }
    }
    const QColor dangerColor = isDark ? QColor(QStringLiteral("#FCA5A5")) : QColor(QStringLiteral("#DC2626"));
    for (const auto &entry : m_dangerMenuButtons) {
        if (entry.first != nullptr) {
            entry.first->setIcon(UiIcons::icon(entry.second, dangerColor, 15));
        }
    }
}

void MainWindow::setupSystemTray()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }

    m_trayIcon = new QSystemTrayIcon(AppInfo::appIcon(), this);
    m_trayIcon->setToolTip(AppInfo::displayName());

    auto *trayMenu = new QMenu(this);
    QAction *openAct = trayMenu->addAction(QStringLiteral("Ouvrir Ca$hfl00d"));
    connect(openAct, &QAction::triggered, this, [this]() {
        showNormal();
        raise();
        activateWindow();
    });

    QAction *addAct = trayMenu->addAction(QStringLiteral("+ Nouvelle transaction"));
    connect(addAct, &QAction::triggered, this, &MainWindow::onQuickAddTransaction);

    trayMenu->addSeparator();
    QAction *quitAct = trayMenu->addAction(QStringLiteral("Quitter"));
    connect(quitAct, &QAction::triggered, this, &QWidget::close);

    m_trayIcon->setContextMenu(trayMenu);
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            showNormal();
            raise();
            activateWindow();
        }
    });
    m_trayIcon->show();
}

void MainWindow::notifyDesktop(const QString &title, const QString &message, bool isWarning)
{
    Q_UNUSED(isWarning)
    if (!m_context.settings().desktopNotificationsEnabled()) {
        return;
    }
    if (m_trayIcon != nullptr && QSystemTrayIcon::supportsMessages()) {
        m_trayIcon->showMessage(title,
                                message,
                                AppInfo::appIcon(),
                                5500);
    }
}

void MainWindow::checkStartupInsights()
{
    if (!m_context.settings().desktopNotificationsEnabled()) {
        return;
    }
    const QList<Debt> dueDebts = m_context.debts().dueSoonOrOverdue(QDate::currentDate(), 3);
    if (!dueDebts.isEmpty()) {
        notifyDesktop(
            QStringLiteral("Échéance de dette proche"),
            QStringLiteral("%1 dette(s) arrivent à échéance (%2).")
                .arg(dueDebts.size())
                .arg(dueDebts.first().title),
            true);
        return;
    }

    const MonthlySummary ms = m_context.statistics().monthlySummary(QDate::currentDate());
    if (ms.income > 0 && ms.net > 0) {
        notifyDesktop(
            QStringLiteral("Santé financière positive"),
            QStringLiteral("Votre solde net du mois est excédentaire (+%1).")
                .arg(AppInfo::formatAmount(ms.net)),
            false);
    }
}

void MainWindow::positionOverlays()
{
    const int mediaOffset = (m_mediaPlayer != nullptr && m_mediaPlayer->isVisible())
                                ? m_mediaPlayer->height()
                                : 0;

    if (m_dock != nullptr) {
        const QSize dockSz = m_dock->sizeHint();
        m_dock->resize(dockSz);
        m_dock->move((width() - dockSz.width()) / 2,
                     height() - dockSz.height() - mediaOffset - 6);
        m_dock->raise();
    }
    if (m_videoPip != nullptr) {
        m_videoPip->setBottomReservedHeight(mediaOffset + 96);
        if (m_videoPip->isVisible()) {
            m_videoPip->raise();
        }
    }
}

void MainWindow::onToggleThemeAnimated()
{
    if (m_floatingThemeBtn == nullptr) {
        m_themeManager->toggle();
        return;
    }

    const QPoint origin = m_floatingThemeBtn->mapTo(this, m_floatingThemeBtn->rect().center());
    const QPixmap oldSnapshot = this->grab();

    m_themeManager->toggle();

    new ThemeTransitionOverlay(oldSnapshot, origin, this);
    if (m_dock != nullptr) {
        m_dock->raise();
    }
}

void MainWindow::onQuickTransfer()
{
    if (m_context.accounts().findAll().size() < 2) {
        QMessageBox::information(
            this,
            QStringLiteral("Deux comptes requis"),
            QStringLiteral("Créez au moins deux comptes dans l'onglet Comptes pour effectuer un transfert."));
        navigateToPage(2);
        return;
    }
    TransferDialog dlg(m_context, this);
    dlg.exec();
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

    const QString msg = QStringLiteral("Budget '%1' dépassé (%2 / %3) !")
                            .arg(st.budget.name,
                                 AppInfo::formatAmount(st.spent),
                                 AppInfo::formatAmount(st.budget.limitAmount));
    notifyDesktop(QStringLiteral("Alerte budget dépassé"), msg, true);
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

void MainWindow::updateTopBalance()
{
    if (m_balancePill == nullptr) {
        return;
    }
    if (m_context.settings().privacyModeEnabled()) {
        m_balancePill->setText(QStringLiteral("•••••• XOF"));
        return;
    }
    m_balancePill->setText(AppInfo::formatAmount(m_context.accounts().totalBalance()));
}

void MainWindow::updateDockBadges()
{
    if (m_dock == nullptr) {
        return;
    }
    int exceededCount = 0;
    const QList<BudgetStatus> statuses = m_context.budgets().allStatuses(QDate::currentDate());
    for (const BudgetStatus &st : statuses) {
        if (st.budget.active && (st.overLimit || st.percentUsed >= 0.85)) {
            ++exceededCount;
        }
    }
    m_dock->setBadgeCount(4, exceededCount);

    const int dueDebts = m_context.debts().dueSoonOrOverdue(QDate::currentDate(), 3).size();
    m_dock->setBadgeCount(6, dueDebts);
}

void MainWindow::updateThemeChrome(ThemeMode mode)
{
    const bool isDark = (mode == ThemeMode::Dark);
    const QColor iconColor = isDark ? QColor(QStringLiteral("#F3F5EE")) : QColor(QStringLiteral("#11130C"));

    if (m_floatingThemeBtn != nullptr) {
        m_floatingThemeBtn->setDarkState(isDark, true);
    }
    if (m_dock != nullptr) {
        m_dock->setThemeMode(mode);
        const ThemePresetInfo preset = m_themeManager->currentPresetInfo();
        m_dock->setAccentColors(
            QColor(isDark ? preset.darkAccent : preset.lightAccent),
            QColor(isDark ? preset.darkAccentInk : preset.lightAccentInk));
    }
    if (m_privacyBtn != nullptr) {
        const bool priv = m_context.settings().privacyModeEnabled();
        m_privacyBtn->setIcon(UiIcons::icon(priv ? UiIcons::Kind::EyeOff : UiIcons::Kind::Eye, iconColor, 17));
    }
    if (m_mediaPlayer != nullptr) {
        m_mediaPlayer->setDarkTheme(isDark);
    }
    refreshToolsMenuIcons(isDark);
    update();
}
