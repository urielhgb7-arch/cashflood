/**
 * @file SimulatorWindow.cpp
 * @brief Implementation de la fenetre de simulation trading, paiement et investissement.
 * @author Groupe 08
 */

#include "views/SimulatorWindow.h"

#include "services/AppContext.h"
#include "services/SettingsService.h"
#include "services/StockService.h"
#include "utils/AppInfo.h"

#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>
#include <QAbstractItemView>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>
#include <cmath>

SimulatorWindow::SimulatorWindow(AppContext &context, QWidget *parent)
    : QDialog(parent)
    , m_context(context)
{
    setWindowTitle(QStringLiteral("Simulateur Trading, Investissement & Paiement"));
    setWindowIcon(AppInfo::appIcon());
    setWindowFlags((windowFlags() | Qt::WindowMinMaxButtonsHint) & ~Qt::WindowContextHelpButtonHint);
    resize(1080, 700);
    setMinimumSize(900, 580);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    // En-tete editorial 60/30/10 + bouton explicite pour ressortir du simulateur
    auto *winHeader = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *winTitle = new QLabel(QStringLiteral("Simulateur Trading, Investissement & Paiement"), this);
    winTitle->setProperty("pageTitle", true);
    auto *winSub = new QLabel(
        QStringLiteral("Portefeuille virtuel et calculateurs isolés de vos comptes réels."),
        this);
    winSub->setProperty("pageSubtitle", true);
    titleCol->addWidget(winTitle);
    titleCol->addWidget(winSub);

    auto *exitSimBtn = new QPushButton(QStringLiteral("Sortir du simulateur"), this);
    exitSimBtn->setCursor(Qt::PointingHandCursor);
    exitSimBtn->setToolTip(QStringLiteral("Fermer le simulateur et revenir à Ca$hfl00d"));
    connect(exitSimBtn, &QPushButton::clicked, this, &QDialog::close);

    winHeader->addLayout(titleCol, 1);
    winHeader->addWidget(exitSimBtn);
    root->addLayout(winHeader);

    auto *tabs = new QTabWidget(this);
    tabs->tabBar()->setFont(QFont(QStringLiteral("Outfit"), 10, QFont::Bold));
    tabs->tabBar()->setElideMode(Qt::ElideNone);
    tabs->tabBar()->setExpanding(false);
    tabs->tabBar()->setUsesScrollButtons(false);

    // =========================================================================
    // Onglet 1 : Simulateur Trading & Investissement boursier
    // =========================================================================
    auto *tradeTab = new QWidget(tabs);
    auto *tradeLay = new QVBoxLayout(tradeTab);
    tradeLay->setContentsMargins(12, 12, 12, 12);
    tradeLay->setSpacing(12);

    auto *topInfoRow = new QHBoxLayout();
    auto *tradeHint = new QLabel(
        QStringLiteral("Portefeuille virtuel isole de vos vrais comptes : achetez et vendez au cours reel pour tester vos gains."),
        tradeTab);
    tradeHint->setProperty("muted", true);
    auto *resetBtn = new QPushButton(QStringLiteral("Réinitialiser (1 000 000 XOF)"), tradeTab);
    resetBtn->setProperty("danger", true);
    resetBtn->setCursor(Qt::PointingHandCursor);
    resetBtn->setToolTip(QStringLiteral("Remettre le portefeuille virtuel à zéro"));
    topInfoRow->addWidget(tradeHint, 1);
    topInfoRow->addWidget(resetBtn);
    tradeLay->addLayout(topInfoRow);

    // 4 cartes KPI
    auto *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(10);
    auto makeKpi = [tradeTab](const QString &cap, const char *prop, QLabel *&outLbl) {
        auto *card = new QFrame(tradeTab);
        card->setProperty("kpiCard", true);
        auto *l = new QVBoxLayout(card);
        l->setContentsMargins(14, 10, 14, 10);
        auto *t = new QLabel(cap, card);
        t->setProperty("kpiTitle", true);
        outLbl = new QLabel(QStringLiteral("0"), card);
        outLbl->setProperty("kpiValue", prop);
        l->addWidget(t);
        l->addWidget(outLbl);
        return card;
    };
    kpiRow->addWidget(makeKpi(QStringLiteral("CASH VIRTUEL"), "true", m_cashLabel), 1);
    kpiRow->addWidget(makeKpi(QStringLiteral("VALEUR POSITIONS"), "true", m_holdingsLabel), 1);
    kpiRow->addWidget(makeKpi(QStringLiteral("PATRIMOINE SIMULE"), "true", m_totalLabel), 1);
    kpiRow->addWidget(makeKpi(QStringLiteral("GAIN / PERTE NET"), "income", m_pnlLabel), 1);
    tradeLay->addLayout(kpiRow);

    // Carte Passage d'ordre (2 rangees aerees sans aucun chevauchement)
    auto *orderCard = new QFrame(tradeTab);
    orderCard->setProperty("card", true);
    auto *orderCol = new QVBoxLayout(orderCard);
    orderCol->setContentsMargins(14, 12, 14, 12);
    orderCol->setSpacing(10);

    auto *orderTopRow = new QHBoxLayout();
    orderTopRow->setSpacing(12);

    m_assetCombo = new QComboBox(orderCard);
    m_assetCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_assetCombo->setMinimumContentsLength(24);
    m_assetCombo->setMinimumWidth(260);
    for (const MarketAsset &a : StockService::marketCatalog()) {
        m_assetCombo->addItem(QStringLiteral("%1 - %2 (%3)").arg(a.symbol, a.name, a.market), a.symbol);
    }

    m_unitPriceLabel = new QLabel(QStringLiteral("Cours : -"), orderCard);
    m_unitPriceLabel->setProperty("mono", true);
    m_unitPriceLabel->setStyleSheet(QStringLiteral("font-weight: 700;"));
    m_unitPriceLabel->setMinimumWidth(190);

    m_orderPreviewLabel = new QLabel(QStringLiteral("Total : -"), orderCard);
    m_orderPreviewLabel->setProperty("mono", true);
    m_orderPreviewLabel->setMinimumWidth(210);

    orderTopRow->addWidget(m_assetCombo, 2);
    orderTopRow->addWidget(m_unitPriceLabel, 1);
    orderTopRow->addWidget(m_orderPreviewLabel, 2);

    auto *orderBotRow = new QHBoxLayout();
    orderBotRow->setSpacing(10);

    m_qtySpin = new QDoubleSpinBox(orderCard);
    m_qtySpin->setRange(0.01, 100000.0);
    m_qtySpin->setDecimals(2);
    m_qtySpin->setValue(1.0);
    m_qtySpin->setMinimumWidth(140);
    m_qtySpin->setPrefix(QStringLiteral("Qté : "));

    m_feePctSpin = new QDoubleSpinBox(orderCard);
    m_feePctSpin->setRange(0.0, 10.0);
    m_feePctSpin->setDecimals(2);
    m_feePctSpin->setSingleStep(0.1);
    m_feePctSpin->setValue(0.50);
    m_feePctSpin->setMinimumWidth(140);
    m_feePctSpin->setSuffix(QStringLiteral(" % frais"));

    auto *buyBtn = new QPushButton(QStringLiteral("Acheter (Payer)"), orderCard);
    buyBtn->setProperty("primary", true);
    buyBtn->setCursor(Qt::PointingHandCursor);
    buyBtn->setToolTip(QStringLiteral("Simuler un achat avec le cash virtuel disponible"));

    auto *sellBtn = new QPushButton(QStringLiteral("Vendre"), orderCard);
    sellBtn->setProperty("danger", true);
    sellBtn->setCursor(Qt::PointingHandCursor);
    sellBtn->setToolTip(QStringLiteral("Vendre la quantité choisie au cours actuel et encaisser le gain"));

    orderBotRow->addWidget(m_qtySpin);
    orderBotRow->addWidget(m_feePctSpin);
    orderBotRow->addStretch(1);
    orderBotRow->addWidget(buyBtn);
    orderBotRow->addWidget(sellBtn);

    orderCol->addLayout(orderTopRow);
    orderCol->addLayout(orderBotRow);
    tradeLay->addWidget(orderCard);

    // Tableaux Positions & Historique
    auto *split = new QSplitter(Qt::Vertical, tradeTab);
    split->setChildrenCollapsible(false);

    m_positionsTable = new QTableWidget(split);
    m_positionsTable->setColumnCount(6);
    m_positionsTable->setHorizontalHeaderLabels({
        QStringLiteral("Actif"),
        QStringLiteral("Quantite"),
        QStringLiteral("Prix achat moyen"),
        QStringLiteral("Cours live"),
        QStringLiteral("Valeur actuelle"),
        QStringLiteral("Gain / Perte latent")
    });
    m_positionsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_positionsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_positionsTable->setAlternatingRowColors(true);
    m_positionsTable->setMouseTracking(true);
    m_positionsTable->viewport()->setMouseTracking(true);
    m_positionsTable->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_positionsTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_positionsTable->verticalHeader()->setVisible(false);
    m_positionsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    m_historyTable = new QTableWidget(split);
    m_historyTable->setColumnCount(7);
    m_historyTable->setHorizontalHeaderLabels({
        QStringLiteral("Heure"),
        QStringLiteral("Operation"),
        QStringLiteral("Actif"),
        QStringLiteral("Quantite"),
        QStringLiteral("Cours"),
        QStringLiteral("Frais"),
        QStringLiteral("Net paye / encaisse")
    });
    m_historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_historyTable->setAlternatingRowColors(true);
    m_historyTable->setMouseTracking(true);
    m_historyTable->viewport()->setMouseTracking(true);
    m_historyTable->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_historyTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_historyTable->verticalHeader()->setVisible(false);
    m_historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    split->addWidget(m_positionsTable);
    split->addWidget(m_historyTable);
    tradeLay->addWidget(split, 1);

    // =========================================================================
    // Onglet 2 : Simulateur de Paiement, Credit & Placement compose
    // =========================================================================
    auto *finTab = new QWidget(tabs);
    auto *finLay = new QVBoxLayout(finTab);
    finLay->setContentsMargins(12, 12, 12, 12);
    finLay->setSpacing(12);

    auto *formsRow = new QHBoxLayout();
    formsRow->setSpacing(14);

    // Bloc A : Achat / Paiement echelonne
    auto *creditBox = new QGroupBox(QStringLiteral("Simulateur de paiement ou achat a credit"), finTab);
    auto *creditForm = new QFormLayout(creditBox);

    m_purchaseAmountSpin = new QSpinBox(creditBox);
    m_purchaseAmountSpin->setRange(1000, 1000000000);
    m_purchaseAmountSpin->setSingleStep(10000);
    m_purchaseAmountSpin->setSuffix(QStringLiteral(" XOF"));
    m_purchaseAmountSpin->setValue(500000);

    m_downPaymentSpin = new QSpinBox(creditBox);
    m_downPaymentSpin->setRange(0, 1000000000);
    m_downPaymentSpin->setSingleStep(10000);
    m_downPaymentSpin->setSuffix(QStringLiteral(" XOF"));
    m_downPaymentSpin->setValue(100000);

    m_creditRateSpin = new QDoubleSpinBox(creditBox);
    m_creditRateSpin->setRange(0.0, 50.0);
    m_creditRateSpin->setDecimals(2);
    m_creditRateSpin->setValue(6.50);
    m_creditRateSpin->setSuffix(QStringLiteral(" % / an"));

    m_creditMonthsSpin = new QSpinBox(creditBox);
    m_creditMonthsSpin->setRange(1, 360);
    m_creditMonthsSpin->setValue(12);
    m_creditMonthsSpin->setSuffix(QStringLiteral(" mois"));

    m_creditResultLabel = new QLabel(creditBox);
    m_creditResultLabel->setWordWrap(true);

    creditForm->addRow(QStringLiteral("Montant achat :"), m_purchaseAmountSpin);
    creditForm->addRow(QStringLiteral("Apport paye au depart :"), m_downPaymentSpin);
    creditForm->addRow(QStringLiteral("Taux annuel :"), m_creditRateSpin);
    creditForm->addRow(QStringLiteral("Duree :"), m_creditMonthsSpin);
    creditForm->addRow(QStringLiteral("Resultat :"), m_creditResultLabel);

    // Bloc B : Epargne / Investissement a interets composes
    auto *investBox = new QGroupBox(QStringLiteral("Simulateur d'investissement et gains composes"), finTab);
    auto *investForm = new QFormLayout(investBox);

    m_investInitialSpin = new QSpinBox(investBox);
    m_investInitialSpin->setRange(0, 1000000000);
    m_investInitialSpin->setSingleStep(10000);
    m_investInitialSpin->setSuffix(QStringLiteral(" XOF"));
    m_investInitialSpin->setValue(200000);

    m_investMonthlySpin = new QSpinBox(investBox);
    m_investMonthlySpin->setRange(0, 100000000);
    m_investMonthlySpin->setSingleStep(5000);
    m_investMonthlySpin->setSuffix(QStringLiteral(" XOF / mois"));
    m_investMonthlySpin->setValue(50000);

    m_investRateSpin = new QDoubleSpinBox(investBox);
    m_investRateSpin->setRange(0.0, 50.0);
    m_investRateSpin->setDecimals(2);
    m_investRateSpin->setValue(8.00);
    m_investRateSpin->setSuffix(QStringLiteral(" % / an"));

    m_investYearsSpin = new QSpinBox(investBox);
    m_investYearsSpin->setRange(1, 40);
    m_investYearsSpin->setValue(5);
    m_investYearsSpin->setSuffix(QStringLiteral(" ans"));

    m_investResultLabel = new QLabel(investBox);
    m_investResultLabel->setWordWrap(true);

    investForm->addRow(QStringLiteral("Capital de depart :"), m_investInitialSpin);
    investForm->addRow(QStringLiteral("Ajout mensuel :"), m_investMonthlySpin);
    investForm->addRow(QStringLiteral("Rendement annuel :"), m_investRateSpin);
    investForm->addRow(QStringLiteral("Horizon :"), m_investYearsSpin);
    investForm->addRow(QStringLiteral("Projection :"), m_investResultLabel);

    formsRow->addWidget(creditBox, 1);
    formsRow->addWidget(investBox, 1);
    finLay->addLayout(formsRow);

    auto *chartCard = new QFrame(finTab);
    chartCard->setProperty("card", true);
    auto *chartLay = new QVBoxLayout(chartCard);
    chartLay->setContentsMargins(8, 8, 8, 8);
    m_investChart = new QtCharts::QChart();
    m_investChart->setBackgroundVisible(false);
    m_investChart->setTitle(QStringLiteral("Evolution simulee : Ce que vous payez vs Ce que vous gagnez"));
    m_investChartView = new QtCharts::QChartView(m_investChart, chartCard);
    m_investChartView->setRenderHint(QPainter::Antialiasing, true);
    m_investChartView->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    chartLay->addWidget(m_investChartView);
    finLay->addWidget(chartCard, 1);

    tabs->addTab(tradeTab, QStringLiteral("Trading & Portefeuille virtuel"));
    tabs->addTab(finTab, QStringLiteral("Paiement & Investissement"));
    root->addWidget(tabs, 1);

    // Connexions
    connect(resetBtn, &QPushButton::clicked, this, &SimulatorWindow::onResetPortfolio);
    connect(buyBtn, &QPushButton::clicked, this, &SimulatorWindow::onBuyClicked);
    connect(sellBtn, &QPushButton::clicked, this, &SimulatorWindow::onSellClicked);
    connect(m_assetCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &SimulatorWindow::onAssetChanged);
    connect(m_qtySpin, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, &SimulatorWindow::updateOrderPreview);
    connect(m_feePctSpin, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, &SimulatorWindow::updateOrderPreview);

    connect(&m_context.stocks(), &StockService::quotesUpdated, this, [this]() {
        updateOrderPreview();
        refreshPortfolioUi();
    });
    connect(&m_context.stocks(), &StockService::fxRatesUpdated, this, [this]() {
        updateOrderPreview();
        refreshPortfolioUi();
    });

    auto connectCalcSpin = [this](QSpinBox *s) {
        connect(s, qOverload<int>(&QSpinBox::valueChanged),
                this, &SimulatorWindow::recalculateFinanceSimulation);
    };
    auto connectCalcDouble = [this](QDoubleSpinBox *s) {
        connect(s, qOverload<double>(&QDoubleSpinBox::valueChanged),
                this, &SimulatorWindow::recalculateFinanceSimulation);
    };
    connectCalcSpin(m_purchaseAmountSpin);
    connectCalcSpin(m_downPaymentSpin);
    connectCalcDouble(m_creditRateSpin);
    connectCalcSpin(m_creditMonthsSpin);
    connectCalcSpin(m_investInitialSpin);
    connectCalcSpin(m_investMonthlySpin);
    connectCalcDouble(m_investRateSpin);
    connectCalcSpin(m_investYearsSpin);

    m_priceTimer = new QTimer(this);
    m_priceTimer->setInterval(10000);
    connect(m_priceTimer, &QTimer::timeout, this, &SimulatorWindow::refreshLivePrices);
    m_priceTimer->start();

    onAssetChanged();
    refreshPortfolioUi();
    recalculateFinanceSimulation();
}

double SimulatorWindow::currentUnitPriceInDisplayCurrency(const QString &symbol) const
{
    const QList<StockQuote> list = m_context.stocks().convertedQuotes(symbol, StockTimeframe::Days30);
    if (!list.isEmpty() && list.last().close > 0.0) {
        return list.last().close;
    }
    const QList<StockQuote> fallback = m_context.stocks().convertedQuotes(symbol, StockTimeframe::Hours24);
    if (!fallback.isEmpty() && fallback.last().close > 0.0) {
        return fallback.last().close;
    }
    return 0.0;
}

void SimulatorWindow::onAssetChanged()
{
    const QString sym = m_assetCombo->currentData().toString();
    if (!sym.isEmpty()) {
        m_context.stocks().refresh(sym, StockTimeframe::Days30);
    }
    updateOrderPreview();
}

void SimulatorWindow::refreshLivePrices()
{
    if (!isVisible()) {
        return;
    }
    const QString selected = m_assetCombo->currentData().toString();
    if (!selected.isEmpty()) {
        m_context.stocks().refresh(selected, StockTimeframe::Days30);
    }
    for (auto it = m_positions.constBegin(); it != m_positions.constEnd(); ++it) {
        if (it.key() != selected) {
            m_context.stocks().refresh(it.key(), StockTimeframe::Days30);
        }
    }
}

void SimulatorWindow::updateOrderPreview()
{
    const QString sym = m_assetCombo->currentData().toString();
    const QString cur = m_context.stocks().displayCurrency();
    const int dec = (cur == QStringLiteral("XOF")) ? 0 : 2;
    const double price = currentUnitPriceInDisplayCurrency(sym);

    if (price <= 0.0) {
        m_unitPriceLabel->setText(QStringLiteral("Cours : chargement..."));
        m_orderPreviewLabel->setText(QStringLiteral("Total : -"));
        return;
    }

    const double gross = price * m_qtySpin->value();
    const double fee = gross * (m_feePctSpin->value() / 100.0);
    m_unitPriceLabel->setText(
        QStringLiteral("Cours : %1 %2").arg(QString::number(price, 'f', dec), cur));
    m_orderPreviewLabel->setText(
        QStringLiteral("Achat : %1 %2 (frais %3)")
            .arg(QString::number(gross + fee, 'f', dec), cur, QString::number(fee, 'f', dec)));
}

void SimulatorWindow::onBuyClicked()
{
    const QString sym = m_assetCombo->currentData().toString();
    const QString cur = m_context.stocks().displayCurrency();
    const int dec = (cur == QStringLiteral("XOF")) ? 0 : 2;
    const double price = currentUnitPriceInDisplayCurrency(sym);
    if (price <= 0.0) {
        QMessageBox::information(this, QStringLiteral("Cours indisponible"),
                                 QStringLiteral("Attendez la fin du chargement du cours pour cet actif."));
        return;
    }

    const double qty = m_qtySpin->value();
    const double gross = price * qty;
    const double fee = gross * (m_feePctSpin->value() / 100.0);
    const double totalCost = gross + fee;

    if (totalCost > m_cash) {
        QMessageBox::warning(this, QStringLiteral("Solde virtuel insuffisant"),
                             QStringLiteral("Cout total (%1 %2) superieur au cash disponible (%3 %2).")
                                 .arg(QString::number(totalCost, 'f', dec), cur,
                                      QString::number(m_cash, 'f', dec)));
        return;
    }

    m_cash -= totalCost;
    Position &pos = m_positions[sym];
    pos.symbol = sym;
    const double oldValue = pos.quantity * pos.avgPrice;
    pos.quantity += qty;
    pos.avgPrice = (oldValue + totalCost) / pos.quantity;

    const int row = 0;
    m_historyTable->insertRow(row);
    m_historyTable->setItem(row, 0, new QTableWidgetItem(QTime::currentTime().toString(QStringLiteral("HH:mm:ss"))));
    auto *opItem = new QTableWidgetItem(QStringLiteral("ACHAT"));
    opItem->setForeground(QBrush(QColor(QStringLiteral("#EF4444"))));
    m_historyTable->setItem(row, 1, opItem);
    m_historyTable->setItem(row, 2, new QTableWidgetItem(sym));
    m_historyTable->setItem(row, 3, new QTableWidgetItem(QString::number(qty, 'f', 2)));
    m_historyTable->setItem(row, 4, new QTableWidgetItem(QString::number(price, 'f', dec)));
    m_historyTable->setItem(row, 5, new QTableWidgetItem(QString::number(fee, 'f', dec)));
    m_historyTable->setItem(row, 6, new QTableWidgetItem(
        QStringLiteral("-%1 %2").arg(QString::number(totalCost, 'f', dec), cur)));

    refreshPortfolioUi();
}

void SimulatorWindow::onSellClicked()
{
    const QString sym = m_assetCombo->currentData().toString();
    if (!m_positions.contains(sym) || m_positions.value(sym).quantity <= 0.0) {
        QMessageBox::information(this, QStringLiteral("Aucune position"),
                                 QStringLiteral("Vous ne detenez pas encore d'actions %1 a vendre.").arg(sym));
        return;
    }

    const QString cur = m_context.stocks().displayCurrency();
    const int dec = (cur == QStringLiteral("XOF")) ? 0 : 2;
    const double price = currentUnitPriceInDisplayCurrency(sym);
    if (price <= 0.0) {
        return;
    }

    Position pos = m_positions.value(sym);
    const double qty = qMin(m_qtySpin->value(), pos.quantity);
    const double gross = price * qty;
    const double fee = gross * (m_feePctSpin->value() / 100.0);
    const double netReceived = gross - fee;
    const double pnlOp = netReceived - (pos.avgPrice * qty);

    m_cash += netReceived;
    m_realizedPnl += pnlOp;
    pos.quantity -= qty;
    if (pos.quantity <= 0.0001) {
        m_positions.remove(sym);
    } else {
        m_positions.insert(sym, pos);
    }

    const int row = 0;
    m_historyTable->insertRow(row);
    m_historyTable->setItem(row, 0, new QTableWidgetItem(QTime::currentTime().toString(QStringLiteral("HH:mm:ss"))));
    auto *opItem = new QTableWidgetItem(QStringLiteral("VENTE"));
    opItem->setForeground(QBrush(QColor(QStringLiteral("#10B981"))));
    m_historyTable->setItem(row, 1, opItem);
    m_historyTable->setItem(row, 2, new QTableWidgetItem(sym));
    m_historyTable->setItem(row, 3, new QTableWidgetItem(QString::number(qty, 'f', 2)));
    m_historyTable->setItem(row, 4, new QTableWidgetItem(QString::number(price, 'f', dec)));
    m_historyTable->setItem(row, 5, new QTableWidgetItem(QString::number(fee, 'f', dec)));
    m_historyTable->setItem(row, 6, new QTableWidgetItem(
        QStringLiteral("+%1 %2 (P&L %3%4)")
            .arg(QString::number(netReceived, 'f', dec),
                 cur,
                 pnlOp >= 0.0 ? QStringLiteral("+") : QString(),
                 QString::number(pnlOp, 'f', dec))));

    refreshPortfolioUi();
}

void SimulatorWindow::onResetPortfolio()
{
    m_positions.clear();
    m_historyTable->setRowCount(0);
    m_cash = m_initialCash;
    m_realizedPnl = 0.0;
    refreshPortfolioUi();
}

void SimulatorWindow::refreshPortfolioUi()
{
    const QString cur = m_context.stocks().displayCurrency();
    const int dec = (cur == QStringLiteral("XOF")) ? 0 : 2;

    double holdingsValue = 0.0;
    m_positionsTable->setRowCount(0);

    for (auto it = m_positions.constBegin(); it != m_positions.constEnd(); ++it) {
        const Position &p = it.value();
        double curPrice = currentUnitPriceInDisplayCurrency(p.symbol);
        if (curPrice <= 0.0) {
            curPrice = p.avgPrice;
        }
        const double val = curPrice * p.quantity;
        const double cost = p.avgPrice * p.quantity;
        const double latent = val - cost;
        const double latentPct = (cost > 0.0) ? (latent / cost * 100.0) : 0.0;
        holdingsValue += val;

        const int r = m_positionsTable->rowCount();
        m_positionsTable->insertRow(r);
        m_positionsTable->setItem(r, 0, new QTableWidgetItem(p.symbol));
        m_positionsTable->setItem(r, 1, new QTableWidgetItem(QString::number(p.quantity, 'f', 2)));
        m_positionsTable->setItem(r, 2, new QTableWidgetItem(QString::number(p.avgPrice, 'f', dec)));
        m_positionsTable->setItem(r, 3, new QTableWidgetItem(QString::number(curPrice, 'f', dec)));
        m_positionsTable->setItem(r, 4, new QTableWidgetItem(QString::number(val, 'f', dec)));
        auto *pnlItem = new QTableWidgetItem(
            QStringLiteral("%1%2 (%3%)")
                .arg(latent >= 0.0 ? QStringLiteral("+") : QString(),
                     QString::number(latent, 'f', dec),
                     QString::number(latentPct, 'f', 2)));
        pnlItem->setForeground(QBrush(QColor(latent >= 0.0 ? QStringLiteral("#10B981")
                                                           : QStringLiteral("#EF4444"))));
        m_positionsTable->setItem(r, 5, pnlItem);
    }

    const double totalSim = m_cash + holdingsValue;
    const double totalPnl = totalSim - m_initialCash;
    const double totalPct = (m_initialCash > 0.0) ? (totalPnl / m_initialCash * 100.0) : 0.0;

    m_cashLabel->setText(QStringLiteral("%1 %2").arg(QString::number(m_cash, 'f', dec), cur));
    m_holdingsLabel->setText(QStringLiteral("%1 %2").arg(QString::number(holdingsValue, 'f', dec), cur));
    m_totalLabel->setText(QStringLiteral("%1 %2").arg(QString::number(totalSim, 'f', dec), cur));
    m_pnlLabel->setText(
        QStringLiteral("%1%2 %3 (%4%)")
            .arg(totalPnl >= 0.0 ? QStringLiteral("+") : QString(),
                 QString::number(totalPnl, 'f', dec),
                 cur,
                 QString::number(totalPct, 'f', 2)));
}

void SimulatorWindow::recalculateFinanceSimulation()
{
    // A. Calcul credit / paiement echelonne
    const double amount = m_purchaseAmountSpin->value();
    const double down = qMin<double>(m_downPaymentSpin->value(), amount);
    const double financed = qMax(0.0, amount - down);
    const int months = qMax(1, m_creditMonthsSpin->value());
    const double monthlyRate = (m_creditRateSpin->value() / 100.0) / 12.0;

    double monthlyPay = 0.0;
    if (monthlyRate > 0.000001) {
        monthlyPay = financed * monthlyRate / (1.0 - std::pow(1.0 + monthlyRate, -months));
    } else {
        monthlyPay = financed / months;
    }
    const double totalPaidCredit = down + monthlyPay * months;
    const double interestCost = totalPaidCredit - amount;

    m_creditResultLabel->setText(
        QStringLiteral("Mensualite : %1 XOF\nTotal paye : %2 XOF\nCout des interets : %3 XOF")
            .arg(QString::number(monthlyPay, 'f', 0),
                 QString::number(totalPaidCredit, 'f', 0),
                 QString::number(interestCost, 'f', 0)));

    // B. Calcul investissement compose annee par annee
    const double initCap = m_investInitialSpin->value();
    const double monthlyAdd = m_investMonthlySpin->value();
    const int years = m_investYearsSpin->value();
    const double rMonth = (m_investRateSpin->value() / 100.0) / 12.0;

    m_investChart->removeAllSeries();
    for (QtCharts::QAbstractAxis *ax : m_investChart->axes()) {
        m_investChart->removeAxis(ax);
    }

    auto *paidSet = new QtCharts::QBarSet(QStringLiteral("Total verse (paye)"));
    paidSet->setColor(QColor(QStringLiteral("#0EA5E9")));
    auto *gainSet = new QtCharts::QBarSet(QStringLiteral("Gains cumules"));
    gainSet->setColor(QColor(QStringLiteral("#10B981")));

    QStringList yearLabels;
    double balance = initCap;
    double contributed = initCap;
    double maxVal = 0.0;

    for (int y = 1; y <= years; ++y) {
        for (int m = 0; m < 12; ++m) {
            balance = balance * (1.0 + rMonth) + monthlyAdd;
            contributed += monthlyAdd;
        }
        const double gain = qMax(0.0, balance - contributed);
        *paidSet << contributed;
        *gainSet << gain;
        yearLabels.append(QStringLiteral("An %1").arg(y));
        maxVal = qMax(maxVal, qMax(contributed, gain));
    }

    const double totalGain = qMax(0.0, balance - contributed);
    m_investResultLabel->setText(
        QStringLiteral("Total paye : %1 XOF\nGains generes : +%2 XOF\nCapital final : %3 XOF")
            .arg(QString::number(contributed, 'f', 0),
                 QString::number(totalGain, 'f', 0),
                 QString::number(balance, 'f', 0)));

    auto *series = new QtCharts::QBarSeries(m_investChart);
    series->append(paidSet);
    series->append(gainSet);

    auto *axisX = new QtCharts::QBarCategoryAxis(m_investChart);
    axisX->append(yearLabels);
    auto *axisY = new QtCharts::QValueAxis(m_investChart);
    axisY->setRange(0, maxVal > 0.0 ? maxVal * 1.15 : 1000.0);
    axisY->setLabelFormat(QStringLiteral("%.0f"));

    const bool dark = (m_context.settings().themeMode() == ThemeMode::Dark);
    const QColor textCol = dark ? QColor(QStringLiteral("#E2E8F0")) : QColor(QStringLiteral("#18181B"));
    const QColor gridCol = dark ? QColor(QStringLiteral("#1F2937")) : QColor(QStringLiteral("#E4E4E7"));
    m_investChart->setTitleBrush(QBrush(textCol));
    m_investChart->legend()->setLabelColor(textCol);
    axisX->setLabelsColor(textCol);
    axisX->setGridLineColor(gridCol);
    axisY->setLabelsColor(textCol);
    axisY->setGridLineColor(gridCol);

    m_investChart->addSeries(series);
    m_investChart->addAxis(axisX, Qt::AlignBottom);
    m_investChart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
}
