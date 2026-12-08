/**
 * @file MainWindow.cpp
 * @brief Implémentation de MainWindow : barre horizontale, lecteur média et transition radiale clair/sombre.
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
#include "views/DashboardView.h"
#include "views/DebtView.h"
#include "views/FloatingThemeButton.h"
#include "views/ImportExportDialog.h"
#include "views/MediaPlayerWidget.h"
#include "views/RecurringView.h"
#include "views/ReportDialog.h"
#include "views/SettingsDialog.h"
#include "views/SimulatorWindow.h"
#include "views/StockView.h"
#include "views/TagManagerDialog.h"
#include "views/ThemeManager.h"
#include "views/TransactionDialog.h"
#include "views/TransactionView.h"
#include "views/UiIcons.h"
#include "views/VideoPipOverlay.h"

#include <QAction>
#include <QButtonGroup>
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

#include <cmath>
#include <QtMath>

namespace {

/**
 * @brief Overlay temporaire affichant la capture de l'ancien thème tout en révélant
 *        le nouveau thème par une onde circulaire partant du bouton flottant.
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

        // Dessine l'ancien thème partout SAUF dans le disque croissant centré sur le bouton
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

} // namespace

MainWindow::MainWindow(AppContext &context, QWidget *parent)
    : QMainWindow(parent)
    , m_context(context)
    , m_themeManager(new ThemeManager(context.settings(), this))
{
    setWindowTitle(AppInfo::displayName());
    setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon.png")));
    resize(1360, 840);
    setMinimumSize(1100, 660);

    // Application immédiate du thème persisté (clair ou sombre)
    const ThemeMode initialMode = m_context.settings().themeMode();
    m_themeManager->apply(initialMode);

    setupLayout();
    setupSystemTray();
    updateThemeChrome(initialMode);

    menuBar()->hide();
    statusBar()->hide();

    // Raccourci clavier Ctrl+T relié à la transition animée
    auto *themeShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+T")), this);
    connect(themeShortcut, &QShortcut::activated, this, &MainWindow::onToggleThemeAnimated);

    connect(&m_context.settings(), &SettingsService::themeModeChanged,
            this, &MainWindow::updateThemeChrome);
    connect(&m_context.budgets(), &BudgetService::budgetExceeded,
            this, &MainWindow::showBudgetAlert);
    connect(&m_context.accounts(), &AccountService::accountsChanged,
            this, &MainWindow::updateTopBalance);
    connect(&m_context, &AppContext::dataReset,
            this, &MainWindow::updateTopBalance);
    connect(&m_context, &AppContext::notificationRequested,
            this, &MainWindow::notifyDesktop);

    updateTopBalance();
    positionFloatingButton();
    QTimer::singleShot(0, this, &MainWindow::positionFloatingButton);
    QTimer::singleShot(1800, this, &MainWindow::checkStartupInsights);
}

MainWindow::~MainWindow()
{
    if (m_videoPip != nullptr && m_videoPip->parent() == nullptr) {
        delete m_videoPip;
        m_videoPip = nullptr;
    }
}

void MainWindow::navigateToPage(int index)
{
    if (QAbstractButton *btn = m_navGroup->button(index)) {
        btn->setChecked(true);
        m_stack->setCurrentIndex(index);
    }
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

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    positionFloatingButton();
}

void MainWindow::setupLayout()
{
    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Barre superieure agrandie et aeree
    auto *topBar = new QFrame(central);
    topBar->setObjectName(QStringLiteral("topBar"));
    topBar->setFixedHeight(70);

    auto *barLayout = new QHBoxLayout(topBar);
    barLayout->setContentsMargins(16, 10, 16, 10);
    barLayout->setSpacing(10);

    auto *logoLabel = new QLabel(topBar);
    logoLabel->setPixmap(QPixmap(QStringLiteral(":/icons/app_icon.png"))
                             .scaled(30, 30, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoLabel->setFixedSize(30, 30);
    logoLabel->setStyleSheet(QStringLiteral("background: transparent;"));

    auto *brandTitle = new QLabel(AppInfo::displayName(), topBar);
    brandTitle->setObjectName(QStringLiteral("brandTitle"));
    brandTitle->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);

    barLayout->addWidget(logoLabel);
    barLayout->addWidget(brandTitle);
    barLayout->addStretch(1);

    auto *navCapsule = new QFrame(topBar);
    navCapsule->setObjectName(QStringLiteral("navCapsule"));
    auto *navLayout = new QHBoxLayout(navCapsule);
    navLayout->setContentsMargins(6, 5, 6, 5);
    navLayout->setSpacing(4);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);

    const QStringList labels = {
        QStringLiteral("Accueil"),
        QStringLiteral("Opérations"),
        QStringLiteral("Comptes"),
        QStringLiteral("Catégories"),
        QStringLiteral("Budgets"),
        QStringLiteral("Échéances"),
        QStringLiteral("Dettes"),
        QStringLiteral("Analyses"),
        QStringLiteral("Bourse")
    };
    const QStringList tooltips = {
        QStringLiteral("Tableau de bord"),
        QStringLiteral("Transactions"),
        QStringLiteral("Comptes"),
        QStringLiteral("Catégories"),
        QStringLiteral("Budgets"),
        QStringLiteral("Transactions récurrentes"),
        QStringLiteral("Dettes et Créances"),
        QStringLiteral("Graphiques et Statistiques"),
        QStringLiteral("Marchés boursiers et BRVM")
    };

    for (int i = 0; i < labels.size(); ++i) {
        auto *tab = new QPushButton(labels.at(i), navCapsule);
        tab->setCheckable(true);
        tab->setProperty("navTab", true);
        tab->setIconSize(QSize(15, 15));
        tab->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        tab->setCursor(Qt::PointingHandCursor);
        tab->setToolTip(tooltips.at(i));
        if (i == 0) {
            tab->setChecked(true);
        }
        m_navGroup->addButton(tab, i);
        navLayout->addWidget(tab);
    }

    barLayout->addWidget(navCapsule);
    barLayout->addStretch(1);

    m_balancePill = new QLabel(QStringLiteral("0 XOF"), topBar);
    m_balancePill->setObjectName(QStringLiteral("balancePill"));
    m_balancePill->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_balancePill->setToolTip(QStringLiteral("Solde total consolidé"));

    auto *quickAddBtn = new QPushButton(QStringLiteral("+ Ajouter"), topBar);
    quickAddBtn->setProperty("primary", true);
    quickAddBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    quickAddBtn->setCursor(Qt::PointingHandCursor);
    quickAddBtn->setToolTip(QStringLiteral("Ajouter une transaction"));

    auto *toolsBtn = new QPushButton(QStringLiteral("Outils ▾"), topBar);
    toolsBtn->setObjectName(QStringLiteral("toolsBtn"));
    toolsBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    toolsBtn->setCursor(Qt::PointingHandCursor);
    toolsBtn->setToolTip(QStringLiteral("Simulateur, PDF, import/export et paramètres"));
    setupToolsMenu(toolsBtn);

    barLayout->addWidget(m_balancePill);
    barLayout->addWidget(quickAddBtn);
    barLayout->addWidget(toolsBtn);
    // Espace reserve en haut a droite pour le bouton flottant lune/soleil
    barLayout->addSpacing(58);

    m_stack = new QStackedWidget(central);
    auto *dashboard = new DashboardView(m_context, m_stack);
    connect(dashboard, &DashboardView::requestAddTransaction, this, &MainWindow::onQuickAddTransaction);
    connect(dashboard, &DashboardView::requestOpenAccounts, this, [this]() { navigateToPage(2); });
    connect(dashboard, &DashboardView::requestLoadDemo, this, &MainWindow::onLoadDemoRequested);

    auto *stockView = new StockView(m_context, m_stack);
    connect(stockView, &StockView::openSimulatorRequested, this, &MainWindow::openSimulator);

    m_stack->addWidget(dashboard);
    m_stack->addWidget(new TransactionView(m_context, m_stack));
    m_stack->addWidget(new AccountView(m_context, m_stack));
    m_stack->addWidget(new CategoryView(m_context, m_stack));
    m_stack->addWidget(new BudgetView(m_context, m_stack));
    m_stack->addWidget(new RecurringView(m_context, m_stack));
    m_stack->addWidget(new DebtView(m_context, m_stack));
    m_stack->addWidget(new ChartsView(m_context, m_stack));
    m_stack->addWidget(stockView);

    // --- Barre lecteur audio/vidéo Windows Media en bas + Vidéo PiP en coin ---
    m_videoPip = new VideoPipOverlay(this);
    m_mediaPlayer = new MediaPlayerWidget(central);
    m_mediaPlayer->setSettingsService(&m_context.settings());
    m_mediaPlayer->setVideoPipOverlay(m_videoPip);

    connect(m_navGroup, qOverload<int>(&QButtonGroup::buttonClicked), m_stack, &QStackedWidget::setCurrentIndex);
    connect(quickAddBtn, &QPushButton::clicked, this, &MainWindow::onQuickAddTransaction);

    rootLayout->addWidget(topBar);
    rootLayout->addWidget(m_stack, 1);
    rootLayout->addWidget(m_mediaPlayer);
    setCentralWidget(central);

    // --- Bouton rond flottant clair/sombre + lecteur vidéo PiP par-dessus l'interface ---
    m_floatingThemeBtn = new FloatingThemeButton(this);
    connect(m_floatingThemeBtn, &QAbstractButton::clicked,
            this, &MainWindow::onToggleThemeAnimated);
    m_videoPip->raise();
}

void MainWindow::setupToolsMenu(QPushButton *toolsBtn)
{
    auto *menu = new QMenu(toolsBtn);

    QAction *simAct = menu->addAction(QStringLiteral("Simulateur Trading et Paiement..."));
    connect(simAct, &QAction::triggered, this, &MainWindow::openSimulator);
    menu->addSeparator();

    QAction *importExportAct = menu->addAction(QStringLiteral("Importer / Exporter (CSV, JSON)..."));
    connect(importExportAct, &QAction::triggered, this, [this]() {
        ImportExportDialog dlg(m_context, this);
        dlg.exec();
    });

    QAction *pdfReportAct = menu->addAction(QStringLiteral("Rapport mensuel PDF..."));
    connect(pdfReportAct, &QAction::triggered, this, [this]() {
        ReportDialog dlg(m_context, this);
        dlg.exec();
    });

    menu->addSeparator();

    QAction *tagsAct = menu->addAction(QStringLiteral("Gérer les étiquettes..."));
    connect(tagsAct, &QAction::triggered, this, [this]() {
        TagManagerDialog dlg(m_context, this);
        dlg.exec();
    });

    QAction *genRecAct = menu->addAction(QStringLiteral("Générer les échéances dues"));
    connect(genRecAct, &QAction::triggered, this, [this]() {
        const int n = m_context.recurrences().generateDue(QDate::currentDate());
        notifyDesktop(QStringLiteral("Échéances récurrentes"),
                      QStringLiteral("%1 opération(s) générée(s) automatiquement.").arg(n));
        QMessageBox::information(this,
                                 QStringLiteral("Échéances"),
                                 QStringLiteral("%1 échéance(s) générée(s).").arg(n));
    });

    menu->addSeparator();

    QAction *demoAct = menu->addAction(QStringLiteral("Charger les données de démonstration"));
    connect(demoAct, &QAction::triggered, this, &MainWindow::onLoadDemoRequested);

    QAction *resetAct = menu->addAction(QStringLiteral("Réinitialiser toutes les données..."));
    connect(resetAct, &QAction::triggered, this, &MainWindow::onResetRequested);

    menu->addSeparator();

    QAction *settingsAct = menu->addAction(QStringLiteral("Paramètres..."));
    connect(settingsAct, &QAction::triggered, this, [this]() {
        SettingsDialog dlg(m_context, *m_themeManager, this);
        dlg.exec();
    });

    QAction *aboutAct = menu->addAction(QStringLiteral("À propos de Ca$hfl00d"));
    connect(aboutAct, &QAction::triggered, this, [this]() {
        QMessageBox::about(
            this,
            QStringLiteral("À propos de %1").arg(AppInfo::displayName()),
            QStringLiteral("<b>%1</b> v%2<br/>Gestion financière personnelle en C++/Qt (SQLite).<br/>Épreuve pratique Qt - Groupe 08.")
                .arg(AppInfo::displayName(), AppInfo::version()));
    });

    menu->addSeparator();
    QAction *quitAct = menu->addAction(QStringLiteral("Quitter"));
    connect(quitAct, &QAction::triggered, this, &QWidget::close);

    toolsBtn->setMenu(menu);
}

void MainWindow::setupSystemTray()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }

    m_trayIcon = new QSystemTrayIcon(QIcon(QStringLiteral(":/icons/app_icon.png")), this);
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
    if (!m_context.settings().desktopNotificationsEnabled()) {
        return;
    }
    if (m_trayIcon != nullptr && QSystemTrayIcon::supportsMessages()) {
        m_trayIcon->showMessage(title,
                                message,
                                isWarning ? QSystemTrayIcon::Warning : QSystemTrayIcon::Information,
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
            QStringLiteral("Échéance dette proche ou dépassée"),
            QStringLiteral("%1 dette(s)/créance(s) nécessitent votre attention (%2).")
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

void MainWindow::positionFloatingButton()
{
    if (m_floatingThemeBtn != nullptr) {
        // Place le bouton lune/soleil dans son emplacement en haut a droite (sans masquer le contenu)
        m_floatingThemeBtn->move(width() - m_floatingThemeBtn->width() - 12,
                                 (70 - m_floatingThemeBtn->height()) / 2);
        m_floatingThemeBtn->raise();
    }
    if (m_videoPip != nullptr) {
        const int mediaOffset = (m_mediaPlayer != nullptr && m_mediaPlayer->isVisible())
                                    ? m_mediaPlayer->height()
                                    : 0;
        m_videoPip->setBottomReservedHeight(mediaOffset + 14);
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

    // 1. Capture l'état actuel avant bascule pour créer l'onde de transition radiale
    const QPoint origin = m_floatingThemeBtn->geometry().center();
    const QPixmap oldSnapshot = this->grab();

    // 2. Bascule immédiatement vers le nouveau thème sous l'overlay
    m_themeManager->toggle();

    // 3. Onde circulaire qui dévoile progressivement le nouveau thème depuis le bouton rond
    new ThemeTransitionOverlay(oldSnapshot, origin, this);
    m_floatingThemeBtn->raise();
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
    if (m_balancePill != nullptr) {
        m_balancePill->setText(AppInfo::formatAmount(m_context.accounts().totalBalance()));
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
        UiIcons::Kind::Debts,
        UiIcons::Kind::Charts,
        UiIcons::Kind::Stocks
    };

    for (int i = 0; i < 9; ++i) {
        if (QAbstractButton *btn = m_navGroup->button(i)) {
            btn->setIcon(UiIcons::icon(navKinds[i], iconColor, 15));
        }
    }

    if (m_floatingThemeBtn != nullptr) {
        m_floatingThemeBtn->setDarkState(isDark, true);
        m_floatingThemeBtn->raise();
    }
    if (m_mediaPlayer != nullptr) {
        m_mediaPlayer->setDarkTheme(isDark);
    }
}
