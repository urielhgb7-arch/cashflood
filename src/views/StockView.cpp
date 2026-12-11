/**
 * @file StockView.cpp
 * @brief Implémentation de la vue boursière : devises, BRVM, catalogue glisser-déposer et bougies OHLC (B7).
 * @author Groupe 08
 */

#include "views/StockView.h"

#include "qtmodels/QuoteTableModel.h"
#include "services/AppContext.h"
#include "services/SettingsService.h"
#include "services/StockService.h"
#include "views/AnimatedGroupCard.h"
#include "views/BrokerTickerWidget.h"
#include "views/ChartSkeletonWidget.h"

#include <QtCharts/QAreaSeries>
#include <QtCharts/QCandlestickSeries>
#include <QtCharts/QCandlestickSet>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QAbstractItemView>
#include <QBrush>
#include <QButtonGroup>
#include <QColor>
#include <QComboBox>
#include <QDataStream>
#include <QDoubleSpinBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QEasingCurve>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QHideEvent>
#include <QLabel>
#include <QLinearGradient>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMimeData>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QShowEvent>
#include <QStackedWidget>
#include <QStyle>
#include <QTableView>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>
#include <QVector>
#include <functional>

namespace {

const QString kCatalogMimeType = QStringLiteral("application/x-cashflood-market-symbol");

/**
 * @brief Liste source du catalogue de marché émettant le symbole exact lors d'un glisser.
 */
class MarketCatalogList : public QListWidget
{
public:
    explicit MarketCatalogList(QWidget *parent = nullptr)
        : QListWidget(parent)
    {
        setDragEnabled(true);
        setDragDropMode(QAbstractItemView::DragOnly);
    }

protected:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QMimeData *mimeData(const QList<QListWidgetItem *> &items) const override
#else
    QMimeData *mimeData(const QList<QListWidgetItem *> items) const override
#endif
    {
        auto *mime = new QMimeData();
        if (!items.isEmpty()) {
            const QString symbol = items.first()->data(Qt::UserRole).toString();
            mime->setData(kCatalogMimeType, symbol.toUtf8());
            mime->setText(symbol);
        }
        return mime;
    }

    QStringList mimeTypes() const override
    {
        return QStringList{kCatalogMimeType, QStringLiteral("text/plain")};
    }
};

/**
 * @brief Liste cible des valeurs suivies acceptant le glisser-déposer depuis le catalogue.
 */
class WatchlistDropList : public QListWidget
{
public:
    using DropCallback = std::function<void(const QString &)>;

    explicit WatchlistDropList(DropCallback onDrop, QWidget *parent = nullptr)
        : QListWidget(parent)
        , m_onDrop(std::move(onDrop))
    {
        setAcceptDrops(true);
        setDropIndicatorShown(true);
        setDragDropMode(QAbstractItemView::DropOnly);
    }

protected:
    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (event->mimeData()->hasFormat(kCatalogMimeType) || event->mimeData()->hasText()) {
            event->acceptProposedAction();
            return;
        }
        QListWidget::dragEnterEvent(event);
    }

    void dragMoveEvent(QDragMoveEvent *event) override
    {
        if (event->mimeData()->hasFormat(kCatalogMimeType) || event->mimeData()->hasText()) {
            event->acceptProposedAction();
            return;
        }
        QListWidget::dragMoveEvent(event);
    }

    void dropEvent(QDropEvent *event) override
    {
        QString symbol;
        if (event->mimeData()->hasFormat(kCatalogMimeType)) {
            symbol = QString::fromUtf8(event->mimeData()->data(kCatalogMimeType));
        } else if (event->mimeData()->hasText()) {
            symbol = event->mimeData()->text();
        }
        symbol = symbol.trimmed().toUpper();
        if (!symbol.isEmpty() && m_onDrop) {
            m_onDrop(symbol);
            event->acceptProposedAction();
            return;
        }
        QListWidget::dropEvent(event);
    }

private:
    DropCallback m_onDrop;
};

/**
 * @brief Conteneur de graphique acceptant aussi directement le dépôt d'un actif du catalogue.
 */
class ChartDropCard : public QFrame
{
public:
    using DropCallback = std::function<void(const QString &)>;

    explicit ChartDropCard(DropCallback onDrop, QWidget *parent = nullptr)
        : QFrame(parent)
        , m_onDrop(std::move(onDrop))
    {
        setAcceptDrops(true);
    }

protected:
    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (event->mimeData()->hasFormat(kCatalogMimeType)) {
            event->acceptProposedAction();
            return;
        }
        QFrame::dragEnterEvent(event);
    }

    void dropEvent(QDropEvent *event) override
    {
        if (event->mimeData()->hasFormat(kCatalogMimeType) && m_onDrop) {
            const QString sym = QString::fromUtf8(event->mimeData()->data(kCatalogMimeType)).trimmed().toUpper();
            if (!sym.isEmpty()) {
                m_onDrop(sym);
                event->acceptProposedAction();
                return;
            }
        }
        QFrame::dropEvent(event);
    }

private:
    DropCallback m_onDrop;
};

QList<StockQuote> bucketCandles(const QList<StockQuote> &input, int maxBuckets)
{
    if (input.size() <= maxBuckets || maxBuckets <= 0) {
        return input;
    }

    QList<StockQuote> out;
    const int n = input.size();
    for (int b = 0; b < maxBuckets; ++b) {
        const int start = (b * n) / maxBuckets;
        const int end = qMax(start + 1, ((b + 1) * n) / maxBuckets);
        StockQuote agg = input.at(start);
        double hi = agg.high;
        double lo = agg.low;
        for (int i = start + 1; i < end && i < n; ++i) {
            const StockQuote &cur = input.at(i);
            hi = qMax(hi, cur.high);
            lo = qMin(lo, cur.low);
            agg.close = cur.close;
            agg.date = cur.date;
            agg.timestamp = cur.timestamp;
        }
        agg.high = hi;
        agg.low = lo;
        out.append(agg);
    }
    return out;
}

} // namespace

StockView::StockView(AppContext &context, QWidget *parent)
    : QWidget(parent)
    , m_context(context)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(12);

    // En-tête compact + ajout manuel de symbole
    auto *headerRow = new QHBoxLayout();
    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Marchés & Bourse (BRVM, Monde)"), this);
    title->setProperty("pageTitle", true);
    auto *subtitle = new QLabel(
        QStringLiteral("Glissez un actif du catalogue vers vos valeurs suivies ou directement sur le graphique."),
        this);
    subtitle->setProperty("pageSubtitle", true);
    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    m_symbolEdit = new QLineEdit(this);
    m_symbolEdit->setPlaceholderText(QStringLiteral("Symbole libre (TSLA, SNTS.BRVM, BTC-USD)..."));
    m_symbolEdit->setFixedWidth(235);
    auto *addBtn = new QPushButton(QStringLiteral("Suivre"), this);
    addBtn->setProperty("primary", true);
    addBtn->setCursor(Qt::PointingHandCursor);
    addBtn->setToolTip(QStringLiteral("Ajouter ce symbole a vos valeurs suivies"));

    auto *simBtn = new QPushButton(QStringLiteral("Simulateur Trading"), this);
    simBtn->setCursor(Qt::PointingHandCursor);
    simBtn->setToolTip(QStringLiteral("Ouvrir la fenetre de simulation d'achat, vente et paiement"));

    auto *divBtn = new QPushButton(QStringLiteral("Dividendes BRVM"), this);
    divBtn->setCursor(Qt::PointingHandCursor);
    divBtn->setToolTip(QStringLiteral("Calendrier indicatif des dividendes BRVM"));

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(m_symbolEdit);
    headerRow->addWidget(addBtn);
    headerRow->addWidget(divBtn);
    headerRow->addWidget(simBtn);

    // Onglets nets de separation des marches (evite de se perdre entre BRVM, Actions et Crypto)
    auto *marketTabRow = new QHBoxLayout();
    marketTabRow->setSpacing(6);
    m_marketModeGroup = new QButtonGroup(this);
    m_marketModeGroup->setExclusive(true);
    const struct { const char *lbl; int idx; } mTabs[] = {
        {"Tous les marchés", 0},
        {"BRVM (XOF)", 1},
        {"Actions US / EU", 2},
        {"Pôle Crypto", 3}
    };
    for (const auto &mt : mTabs) {
        auto *b = new QPushButton(QString::fromUtf8(mt.lbl), this);
        b->setCheckable(true);
        b->setProperty("segment", true);
        b->setCursor(Qt::PointingHandCursor);
        if (mt.idx == 0) {
            b->setChecked(true);
        }
        m_marketModeGroup->addButton(b, mt.idx);
        marketTabRow->addWidget(b);
    }
    marketTabRow->addStretch();

    // Barre alerte de prix sur l'actif actif
    m_alertThresholdSpin = new QDoubleSpinBox(this);
    m_alertThresholdSpin->setRange(0.0, 1000000000.0);
    m_alertThresholdSpin->setDecimals(2);
    m_alertThresholdSpin->setPrefix(QStringLiteral("Seuil : "));
    m_alertThresholdSpin->setFixedWidth(160);
    auto *setAlertBtn = new QPushButton(QStringLiteral("Alerte prix"), this);
    setAlertBtn->setCursor(Qt::PointingHandCursor);
    setAlertBtn->setToolTip(QStringLiteral("Recevoir une notification PC si le cours dépasse ce seuil"));
    marketTabRow->addWidget(m_alertThresholdSpin);
    marketTabRow->addWidget(setAlertBtn);

    auto *body = new QHBoxLayout();
    body->setSpacing(14);

    // --- Colonne gauche : Valeurs suivies (zone de dépôt) + Catalogue du marché (source glissable) ---
    auto *leftColumn = new QVBoxLayout();
    leftColumn->setSpacing(10);

    auto *watchCard = new QFrame(this);
    watchCard->setProperty("card", true);
    watchCard->setFixedWidth(260);
    auto *watchLay = new QVBoxLayout(watchCard);
    watchLay->setContentsMargins(10, 10, 10, 10);
    watchLay->setSpacing(6);

    auto *watchHeader = new QHBoxLayout();
    auto *watchLabel = new QLabel(QStringLiteral("MES VALEURS SUIVIES"), watchCard);
    watchLabel->setProperty("kpiTitle", true);
    auto *removeBtn = new QPushButton(QStringLiteral("Retirer"), watchCard);
    removeBtn->setProperty("danger", true);
    removeBtn->setCursor(Qt::PointingHandCursor);
    watchHeader->addWidget(watchLabel, 1);
    watchHeader->addWidget(removeBtn);

    m_symbolsList = new WatchlistDropList(
        [this](const QString &sym) { followAndSelectSymbol(sym); }, watchCard);
    m_symbolsList->setStyleSheet(QStringLiteral("border: none; background: transparent;"));
    m_symbolsList->setCursor(Qt::PointingHandCursor);
    m_symbolsList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_symbolsList->verticalScrollBar()->setSingleStep(14);
    m_symbolsList->setMaximumHeight(165);

    watchLay->addLayout(watchHeader);
    watchLay->addWidget(m_symbolsList);

    // Catalogue du marché (BRVM, US, Europe, Crypto & Indices)
    auto *catalogCard = new QFrame(this);
    catalogCard->setProperty("card", true);
    catalogCard->setFixedWidth(260);
    auto *catLay = new QVBoxLayout(catalogCard);
    catLay->setContentsMargins(10, 10, 10, 10);
    catLay->setSpacing(6);

    auto *catHeadRow = new QHBoxLayout();
    auto *catLabel = new QLabel(QStringLiteral("CATALOGUE DU MARCHÉ"), catalogCard);
    catLabel->setProperty("kpiTitle", true);
    auto *grpModeBtn = new QPushButton(QStringLiteral("Groupé"), catalogCard);
    grpModeBtn->setCheckable(true);
    grpModeBtn->setChecked(true);
    grpModeBtn->setProperty("segment", true);
    grpModeBtn->setCursor(Qt::PointingHandCursor);
    auto *listModeBtn = new QPushButton(QStringLiteral("Glisser"), catalogCard);
    listModeBtn->setCheckable(true);
    listModeBtn->setProperty("segment", true);
    listModeBtn->setCursor(Qt::PointingHandCursor);
    auto *catModeGrp = new QButtonGroup(catalogCard);
    catModeGrp->setExclusive(true);
    catModeGrp->addButton(grpModeBtn, 0);
    catModeGrp->addButton(listModeBtn, 1);
    catHeadRow->addWidget(catLabel, 1);
    catHeadRow->addWidget(grpModeBtn);
    catHeadRow->addWidget(listModeBtn);

    m_catalogSearch = new QLineEdit(catalogCard);
    m_catalogSearch->setPlaceholderText(QStringLiteral("Filtrer (Sonatel, Apple, BRVM...)"));

    m_marketFilterCombo = new QComboBox(catalogCard);
    m_marketFilterCombo->addItem(QStringLiteral("Tous les marchés"), QString());
    m_marketFilterCombo->addItem(QStringLiteral("BRVM (UEMOA - XOF)"), QStringLiteral("BRVM"));
    m_marketFilterCombo->addItem(QStringLiteral("Actions US (USD)"), QStringLiteral("US"));
    m_marketFilterCombo->addItem(QStringLiteral("Actions Europe (EUR)"), QStringLiteral("Europe"));
    m_marketFilterCombo->addItem(QStringLiteral("Pôle Crypto (Tous)"), QStringLiteral("CRYPTO_ALL"));
    m_marketFilterCombo->addItem(QStringLiteral("  Crypto - Majeurs"), QStringLiteral("Crypto - Majeurs"));
    m_marketFilterCombo->addItem(QStringLiteral("  Crypto - Stablecoins & Alt"), QStringLiteral("Crypto - Stablecoins"));
    m_marketFilterCombo->addItem(QStringLiteral("Indices & Or"), QStringLiteral("Indices & Or"));

    m_catalogStack = new QStackedWidget(catalogCard);

    m_catalogScroll = new QScrollArea(m_catalogStack);
    m_catalogScroll->setWidgetResizable(true);
    m_catalogScroll->setFrameShape(QFrame::NoFrame);
    m_catalogGroupsContainer = new QWidget(m_catalogScroll);
    m_catalogGroupsContainer->setObjectName(QStringLiteral("scrollContent"));
    auto *catGrpLay = new QVBoxLayout(m_catalogGroupsContainer);
    catGrpLay->setContentsMargins(0, 0, 2, 0);
    catGrpLay->setSpacing(8);
    catGrpLay->addStretch();
    m_catalogScroll->setWidget(m_catalogGroupsContainer);

    m_catalogList = new MarketCatalogList(m_catalogStack);
    m_catalogList->setStyleSheet(QStringLiteral("border: none; background: transparent;"));
    m_catalogList->setMouseTracking(true);
    m_catalogList->viewport()->setMouseTracking(true);
    m_catalogList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_catalogList->verticalScrollBar()->setSingleStep(14);
    m_catalogList->setCursor(Qt::OpenHandCursor);

    m_catalogStack->addWidget(m_catalogScroll);
    m_catalogStack->addWidget(m_catalogList);
    m_catalogStack->setCurrentIndex(0);

    connect(catModeGrp, qOverload<int>(&QButtonGroup::buttonClicked), this, [this](int idx) {
        m_catalogGroupedMode = (idx == 0);
        m_catalogStack->setCurrentIndex(m_catalogGroupedMode ? 0 : 1);
        populateMarketCatalog();
    });

    catLay->addLayout(catHeadRow);
    catLay->addWidget(m_catalogSearch);
    catLay->addWidget(m_marketFilterCombo);
    catLay->addWidget(m_catalogStack, 1);

    leftColumn->addWidget(watchCard);
    leftColumn->addWidget(catalogCard, 1);

    // Colonne droite : Devise, Style, Chronologie, Graphique
    auto *rightPane = new QVBoxLayout();
    rightPane->setSpacing(10);

    auto *chartCard = new ChartDropCard([this](const QString &sym) { followAndSelectSymbol(sym); }, this);
    chartCard->setProperty("card", true);
    auto *chartCardLay = new QVBoxLayout(chartCard);
    chartCardLay->setContentsMargins(16, 14, 16, 12);
    chartCardLay->setSpacing(10);

    auto *topBar = new QHBoxLayout();
    topBar->setSpacing(8);

    m_symbolHeaderLabel = new QLabel(QStringLiteral("-"), chartCard);
    m_symbolHeaderLabel->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; background: transparent;"));

    m_priceLabel = new QLabel(QStringLiteral("-"), chartCard);
    m_priceLabel->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700; background: transparent;"));
    m_priceLabel->setProperty("mono", true);

    m_pairEquivLabel = new QLabel(chartCard);
    m_pairEquivLabel->setProperty("badge", QStringLiteral("neutral"));
    m_pairEquivLabel->setVisible(false);

    m_changePill = new QLabel(QStringLiteral("0.00 %"), chartCard);
    m_changePill->setProperty("badge", QStringLiteral("neutral"));

    m_currencyCombo = new QComboBox(chartCard);
    m_currencyCombo->addItems(QStringList{
        QStringLiteral("XOF"),
        QStringLiteral("EUR"),
        QStringLiteral("USD"),
        QStringLiteral("GBP")
    });
    const int curIdx = m_currencyCombo->findText(m_context.stocks().displayCurrency());
    m_currencyCombo->setCurrentIndex(curIdx >= 0 ? curIdx : 0);
    m_currencyCombo->setToolTip(QStringLiteral("Devise d'affichage des cours"));

    m_styleGroup = new QButtonGroup(this);
    m_styleGroup->setExclusive(true);

    auto *lineBtn = new QPushButton(QStringLiteral("Courbe"), chartCard);
    lineBtn->setCheckable(true);
    lineBtn->setProperty("segment", true);
    lineBtn->setCursor(Qt::PointingHandCursor);

    auto *candleBtn = new QPushButton(QStringLiteral("Bougies"), chartCard);
    candleBtn->setCheckable(true);
    candleBtn->setChecked(true);
    candleBtn->setProperty("segment", true);
    candleBtn->setCursor(Qt::PointingHandCursor);

    m_styleGroup->addButton(lineBtn, static_cast<int>(StockChartStyle::Line));
    m_styleGroup->addButton(candleBtn, static_cast<int>(StockChartStyle::Candlestick));

    auto *refreshBtn = new QPushButton(QStringLiteral("Actualiser"), chartCard);
    refreshBtn->setCursor(Qt::PointingHandCursor);
    refreshBtn->setToolTip(QStringLiteral("Forcer un rechargement immediat des cours"));

    m_liveBtn = new QPushButton(QStringLiteral("Live auto"), chartCard);
    m_liveBtn->setCheckable(true);
    m_liveBtn->setChecked(true);
    m_liveBtn->setProperty("segment", true);
    m_liveBtn->setCursor(Qt::PointingHandCursor);
    m_liveBtn->setToolTip(QStringLiteral("Actualisation rapide en continu toutes les 2 secondes"));

    topBar->addWidget(m_symbolHeaderLabel);
    topBar->addWidget(m_priceLabel);
    topBar->addWidget(m_pairEquivLabel);
    topBar->addWidget(m_changePill);
    topBar->addStretch();
    topBar->addWidget(new QLabel(QStringLiteral("Devise :"), chartCard));
    topBar->addWidget(m_currencyCombo);
    topBar->addWidget(lineBtn);
    topBar->addWidget(candleBtn);
    topBar->addWidget(m_liveBtn);
    topBar->addWidget(refreshBtn);

    // 8 horizons chronologiques
    auto *tfBar = new QHBoxLayout();
    tfBar->setSpacing(6);
    m_timeframeGroup = new QButtonGroup(this);
    m_timeframeGroup->setExclusive(true);

    struct TimeframeOption {
        const char *label;
        StockTimeframe tf;
    };
    const TimeframeOption options[] = {
        {"1h", StockTimeframe::Hour1},
        {"24h", StockTimeframe::Hours24},
        {"1 sem.", StockTimeframe::Week1},
        {"14 j", StockTimeframe::Days14},
        {"30 j", StockTimeframe::Days30},
        {"1 an", StockTimeframe::Year1},
        {"5 ans", StockTimeframe::Years5},
        {"Max", StockTimeframe::Max}
    };

    for (const TimeframeOption &opt : options) {
        auto *btn = new QPushButton(QString::fromUtf8(opt.label), chartCard);
        btn->setCheckable(true);
        btn->setProperty("segment", true);
        btn->setCursor(Qt::PointingHandCursor);
        if (opt.tf == m_timeframe) {
            btn->setChecked(true);
        }
        m_timeframeGroup->addButton(btn, static_cast<int>(opt.tf));
        tfBar->addWidget(btn);
    }
    tfBar->addStretch();

    m_toggleTableBtn = new QPushButton(QStringLiteral("Historique ▾"), chartCard);
    m_toggleTableBtn->setCheckable(true);
    m_toggleTableBtn->setProperty("segment", true);
    m_toggleTableBtn->setCursor(Qt::PointingHandCursor);
    tfBar->addWidget(m_toggleTableBtn);

    m_chart = new QtCharts::QChart();
    m_chart->legend()->hide();
    m_chart->setBackgroundVisible(false);
    m_chart->setMargins(QMargins(6, 8, 22, 6));
    m_chart->setAnimationDuration(140);
    m_chart->setAnimationEasingCurve(QEasingCurve::OutCubic);
    m_chartView = new QtCharts::QChartView(m_chart, chartCard);
    m_chartView->setRenderHint(QPainter::Antialiasing, true);
    m_chartView->setStyleSheet(QStringLiteral("background: transparent; border: none;"));

    m_skeletonWidget = new ChartSkeletonWidget(chartCard);
    m_skeletonWidget->setDarkMode(m_context.settings().themeMode() == ThemeMode::Dark);

    m_chartStack = new QStackedWidget(chartCard);
    m_chartStack->addWidget(m_chartView);
    m_chartStack->addWidget(m_skeletonWidget);
    m_chartStack->setCurrentIndex(1);

    m_statusLabel = new QLabel(QStringLiteral("Survolez les bougies pour inspecter une séance."), chartCard);
    m_statusLabel->setProperty("muted", true);

    chartCardLay->addLayout(topBar);
    chartCardLay->addLayout(tfBar);
    chartCardLay->addWidget(m_chartStack, 1);
    chartCardLay->addWidget(m_statusLabel);

    // Panneau Convertisseur Crypto / Devises instantane (visible sur actifs Crypto ou sur demande)
    m_cryptoConvCard = new QFrame(this);
    m_cryptoConvCard->setProperty("card", true);
    auto *convLay = new QHBoxLayout(m_cryptoConvCard);
    convLay->setContentsMargins(12, 8, 12, 8);
    convLay->setSpacing(10);
    auto *convTitle = new QLabel(QStringLiteral("Convertisseur rapide XOF -> Actif :"), m_cryptoConvCard);
    convTitle->setProperty("sectionTitle", true);
    m_convXofSpin = new QDoubleSpinBox(m_cryptoConvCard);
    m_convXofSpin->setRange(0.0, 10000000000.0);
    m_convXofSpin->setDecimals(0);
    m_convXofSpin->setSingleStep(10000.0);
    m_convXofSpin->setSuffix(QStringLiteral(" XOF"));
    m_convXofSpin->setValue(100000.0);
    m_convResultLabel = new QLabel(QStringLiteral("= -"), m_cryptoConvCard);
    m_convResultLabel->setProperty("mono", true);
    convLay->addWidget(convTitle);
    convLay->addWidget(m_convXofSpin);
    convLay->addWidget(m_convResultLabel, 1);
    m_cryptoConvCard->setVisible(false);

    m_quoteModel = new QuoteTableModel(this);
    m_historyCard = new QFrame(this);
    m_historyCard->setProperty("card", true);
    auto *histLay = new QVBoxLayout(m_historyCard);
    histLay->setContentsMargins(8, 8, 8, 8);

    m_table = new QTableView(m_historyCard);
    m_table->setStyleSheet(QStringLiteral("QTableView { border: none; background: transparent; }"));
    m_table->setModel(m_quoteModel);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_table->verticalScrollBar()->setSingleStep(14);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setCursor(Qt::PointingHandCursor);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(32);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setMinimumHeight(140);
    m_table->setMaximumHeight(210);
    histLay->addWidget(m_table);
    m_historyCard->setVisible(false);

    rightPane->addWidget(chartCard, 1);
    rightPane->addWidget(m_cryptoConvCard);
    rightPane->addWidget(m_historyCard);

    body->addLayout(leftColumn);
    body->addLayout(rightPane, 1);

    m_ticker = new BrokerTickerWidget(this);

    layout->addLayout(headerRow);
    layout->addLayout(marketTabRow);
    layout->addWidget(m_ticker);
    layout->addLayout(body, 1);

    connect(addBtn, &QPushButton::clicked, this, &StockView::onAddSymbol);
    connect(simBtn, &QPushButton::clicked, this, &StockView::openSimulatorRequested);
    connect(divBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(
            this,
            QStringLiteral("Calendrier indicatif Dividendes BRVM"),
            QStringLiteral("Principaux détachements BRVM (à titre indicatif) :\n\n"
                           "- Sonatel (SNTS.BRVM) : Mai / Juin (~7.2 % rendement)\n"
                           "- Orange CI (ORAC.BRVM) : Mai / Juin (~6.8 % rendement)\n"
                           "- SGBCI (SGBC.BRVM) : Juin (~6.5 % rendement)\n"
                           "- Bank of Africa CI (BOAC.BRVM) : Juin / Juillet (~7.5 % rendement)\n"
                           "- TotalEnergies CI (TTLC.BRVM) : Juillet (~5.9 % rendement)"));
    });
    connect(setAlertBtn, &QPushButton::clicked, this, [this]() {
        const QString sym = currentSymbol();
        const double threshold = m_alertThresholdSpin->value();
        if (!sym.isEmpty() && threshold > 0.0) {
            m_priceAlerts.insert(sym, threshold);
            m_statusLabel->setText(QStringLiteral("Alerte enregistrée : notification dès que %1 >= %2")
                                       .arg(sym)
                                       .arg(QString::number(threshold, 'f', 2)));
        }
    });
    connect(m_convXofSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this]() {
        updateCryptoConverter(m_lastDisplayedPrice);
    });
    connect(m_marketModeGroup, qOverload<int>(&QButtonGroup::buttonClicked), this, [this](int modeId) {
        if (modeId == 0) {
            m_marketFilterCombo->setCurrentIndex(0);
        } else if (modeId == 1) {
            m_marketFilterCombo->setCurrentIndex(m_marketFilterCombo->findData(QStringLiteral("BRVM")));
        } else if (modeId == 2) {
            m_marketFilterCombo->setCurrentIndex(m_marketFilterCombo->findData(QStringLiteral("US")));
        } else if (modeId == 3) {
            m_marketFilterCombo->setCurrentIndex(m_marketFilterCombo->findData(QStringLiteral("CRYPTO_ALL")));
            if (!m_context.stocks().watchedSymbols().contains(QStringLiteral("BTC-USD"))) {
                followAndSelectSymbol(QStringLiteral("BTC-USD"));
            } else {
                focusSymbol(QStringLiteral("BTC-USD"));
            }
        }
    });
    connect(m_symbolEdit, &QLineEdit::returnPressed, this, &StockView::onAddSymbol);
    connect(removeBtn, &QPushButton::clicked, this, &StockView::onRemoveSymbol);
    connect(refreshBtn, &QPushButton::clicked, this, &StockView::onRefreshSelected);
    connect(m_catalogSearch, &QLineEdit::textChanged, this, &StockView::onCatalogFilterChanged);
    connect(m_marketFilterCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &StockView::onCatalogFilterChanged);
    connect(m_catalogList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        if (item != nullptr) {
            followAndSelectSymbol(item->data(Qt::UserRole).toString());
        }
    });

    connect(m_currencyCombo, &QComboBox::currentTextChanged, this, [this](const QString &cur) {
        m_context.stocks().setDisplayCurrency(cur);
        refreshTickerItems();
        const QString sym = currentSymbol();
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
        }
    });
    connect(m_ticker, &BrokerTickerWidget::symbolClicked, this, &StockView::focusSymbol);

    connect(m_toggleTableBtn, &QPushButton::toggled, this, [this](bool visible) {
        m_historyCard->setVisible(visible);
        m_toggleTableBtn->setText(visible ? QStringLiteral("Historique ▴")
                                          : QStringLiteral("Historique ▾"));
    });

    connect(m_styleGroup, qOverload<int>(&QButtonGroup::buttonClicked), this, [this](int id) {
        m_chartStyle = static_cast<StockChartStyle>(id);
        const QString sym = currentSymbol();
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
        }
    });

    connect(m_timeframeGroup, qOverload<int>(&QButtonGroup::buttonClicked), this, [this](int id) {
        m_timeframe = static_cast<StockTimeframe>(id);
        const QString sym = currentSymbol();
        if (sym.isEmpty()) {
            return;
        }
        displaySymbolQuotes(sym);
        m_statusLabel->setText(QStringLiteral("Actualisation en direct de %1...").arg(sym));
        m_context.stocks().refresh(sym, m_timeframe);
        preloadWatchedQuotes();
        refreshTickerItems();
    });

    connect(m_symbolsList, &QListWidget::currentTextChanged, this, [this](const QString &sym) {
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
            m_context.stocks().refresh(sym, m_timeframe);
        }
    });

    m_liveTimer = new QTimer(this);
    m_liveTimer->setInterval(2000);
    connect(m_liveTimer, &QTimer::timeout, this, &StockView::onLiveTick);
    connect(m_liveBtn, &QPushButton::toggled, this, [this](bool enabled) {
        if (m_ticker != nullptr) {
            m_ticker->setRunning(enabled && isVisible());
        }
        if (enabled) {
            m_liveTimer->start();
            onLiveTick();
        } else {
            m_liveTimer->stop();
        }
    });

    connect(&m_context.stocks(), &StockService::quotesUpdated, this, &StockView::onQuotesUpdated);
    connect(&m_context.stocks(), &StockService::refreshFailed, this, &StockView::onRefreshFailed);
    connect(&m_context.stocks(), &StockService::fxRatesUpdated, this, [this]() {
        refreshTickerItems();
        const QString sym = currentSymbol();
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
        }
    });
    connect(&m_context.settings(), &SettingsService::themeModeChanged, this, [this]() {
        if (m_skeletonWidget != nullptr) {
            m_skeletonWidget->setDarkMode(m_context.settings().themeMode() == ThemeMode::Dark);
        }
        const QString sym = currentSymbol();
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
        }
    });

    populateMarketCatalog();
    reloadSymbolsList();
    preloadWatchedQuotes();
    refreshTickerItems();
    m_context.stocks().refreshFxRates();
    m_liveTimer->start();
}

void StockView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_ticker != nullptr) {
        m_ticker->setRunning(m_liveBtn->isChecked());
    }
    preloadWatchedQuotes();
    onLiveTick();
}

void StockView::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    if (m_ticker != nullptr) {
        m_ticker->setRunning(false);
    }
}

void StockView::onLiveTick()
{
    if (!isVisible() || !m_liveBtn->isChecked()) {
        return;
    }
    const QString sym = currentSymbol();
    if (!sym.isEmpty()) {
        m_context.stocks().refresh(sym, m_timeframe);
    }
    ++m_liveTickCount;
    const QStringList watched = tickerSymbols();
    if (watched.size() > 1 && m_liveTickCount % 2 == 0) {
        const QString extra = watched.at(m_tickerCursor % watched.size());
        m_tickerCursor = (m_tickerCursor + 1) % watched.size();
        if (extra.compare(sym, Qt::CaseInsensitive) != 0) {
            m_context.stocks().refresh(extra, m_timeframe);
        }
    }
    if (m_liveTickCount % 15 == 0) {
        m_context.stocks().refreshFxRates();
    }
}

void StockView::focusSymbol(const QString &symbol)
{
    followAndSelectSymbol(symbol);
}

void StockView::followAndSelectSymbol(const QString &symbol)
{
    const QString clean = symbol.trimmed().toUpper();
    if (clean.isEmpty()) {
        return;
    }

    m_context.stocks().addSymbol(clean);
    reloadSymbolsList();

    const QList<QListWidgetItem *> found = m_symbolsList->findItems(clean, Qt::MatchExactly);
    if (!found.isEmpty()) {
        m_symbolsList->setCurrentItem(found.first());
    }
}

void StockView::onAddSymbol()
{
    const QString sym = m_symbolEdit->text().trimmed().toUpper();
    if (sym.isEmpty()) {
        return;
    }
    m_symbolEdit->clear();
    followAndSelectSymbol(sym);
}

void StockView::onRemoveSymbol()
{
    const QString sym = currentSymbol();
    if (sym.isEmpty()) {
        return;
    }
    if (m_context.stocks().removeSymbol(sym)) {
        reloadSymbolsList();
        refreshTickerItems();
    }
}

void StockView::onRefreshSelected()
{
    const QString sym = currentSymbol();
    if (sym.isEmpty()) {
        return;
    }
    m_statusLabel->setText(QStringLiteral("Actualisation en direct de %1...").arg(sym));
    m_context.stocks().refresh(sym, m_timeframe);
}

void StockView::onCatalogFilterChanged()
{
    populateMarketCatalog();
}

void StockView::onQuotesUpdated(const QString &symbol, StockTimeframe timeframe)
{
    if (timeframe == m_timeframe) {
        refreshTickerItems();
        if (currentSymbol().compare(symbol, Qt::CaseInsensitive) == 0) {
            displaySymbolQuotes(symbol);
        }
    }
}

void StockView::onRefreshFailed(const QString &symbol, StockTimeframe timeframe, const QString &message)
{
    if (timeframe == m_timeframe && currentSymbol().compare(symbol, Qt::CaseInsensitive) == 0) {
        m_statusLabel->setText(QStringLiteral("Mode local (%1) : %2").arg(symbol, message));
    }
}

void StockView::reloadSymbolsList()
{
    const QString prev = currentSymbol();
    m_symbolsList->blockSignals(true);
    m_symbolsList->clear();
    m_symbolsList->addItems(m_context.stocks().watchedSymbols());
    m_symbolsList->blockSignals(false);

    const QList<QListWidgetItem *> found = m_symbolsList->findItems(prev, Qt::MatchExactly);
    if (!found.isEmpty()) {
        m_symbolsList->setCurrentItem(found.first());
    } else if (m_symbolsList->count() > 0) {
        m_symbolsList->setCurrentRow(0);
    }
}

void StockView::populateMarketCatalog()
{
    const QString query = m_catalogSearch->text().trimmed();
    const QString marketFilter = m_marketFilterCombo->currentData().toString();

    m_catalogList->clear();

    QList<MarketAsset> filtered;
    for (const MarketAsset &asset : StockService::marketCatalog()) {
        if (marketFilter == QStringLiteral("CRYPTO_ALL")) {
            if (!asset.market.startsWith(QStringLiteral("Crypto"))) {
                continue;
            }
        } else if (!marketFilter.isEmpty() && asset.market != marketFilter) {
            continue;
        }
        if (!query.isEmpty()
            && !asset.symbol.contains(query, Qt::CaseInsensitive)
            && !asset.name.contains(query, Qt::CaseInsensitive)
            && !asset.market.contains(query, Qt::CaseInsensitive)) {
            continue;
        }
        filtered.append(asset);

        auto *item = new QListWidgetItem(
            QStringLiteral("%1 - %2 (%3)").arg(asset.symbol, asset.name, asset.currency),
            m_catalogList);
        item->setData(Qt::UserRole, asset.symbol);
        item->setToolTip(QStringLiteral("Glissez vers 'Mes valeurs suivies' ou double-cliquez pour suivre"));
    }

    auto *grpLay = static_cast<QVBoxLayout *>(m_catalogGroupsContainer->layout());
    while (grpLay->count() > 0) {
        QLayoutItem *it = grpLay->takeAt(0);
        if (it->widget() != nullptr) {
            it->widget()->deleteLater();
        }
        delete it;
    }

    if (!m_catalogGroupedMode) {
        grpLay->addStretch();
        return;
    }

    struct MGroup { QString title; QColor color; QList<MarketAsset> assets; };
    QList<MGroup> groups;
    QMap<QString, int> gIdx;

    auto marketColor = [](const QString &m) {
        if (m == QStringLiteral("BRVM")) return QColor(QStringLiteral("#10B981"));
        if (m.startsWith(QStringLiteral("Crypto"))) return QColor(QStringLiteral("#F59E0B"));
        if (m == QStringLiteral("US")) return QColor(QStringLiteral("#2563EB"));
        if (m == QStringLiteral("Europe")) return QColor(QStringLiteral("#6366F1"));
        return QColor(QStringLiteral("#EC4899"));
    };

    for (const MarketAsset &asset : filtered) {
        if (!gIdx.contains(asset.market)) {
            gIdx.insert(asset.market, groups.size());
            groups.append({asset.market, marketColor(asset.market), {}});
        }
        groups[gIdx.value(asset.market)].assets.append(asset);
    }

    int cardIdx = 0;
    for (const MGroup &g : groups) {
        auto *card = new AnimatedGroupCard(
            g.title,
            QString::number(g.assets.size()),
            QString(),
            g.color,
            g.color,
            qMin(cardIdx * 40, 200),
            m_catalogGroupsContainer);

        for (const MarketAsset &a : g.assets) {
            auto *rowBtn = new QPushButton(
                QStringLiteral("%1  ·  %2 (%3)").arg(a.symbol, a.name, a.currency), card);
            rowBtn->setProperty("groupRow", true);
            rowBtn->setStyleSheet(QStringLiteral("text-align: left; padding: 6px 10px; border: none; border-radius: 0px; font-size: 12px;"));
            rowBtn->setCursor(Qt::PointingHandCursor);
            rowBtn->setToolTip(QStringLiteral("Cliquer pour afficher %1 sur le graphique").arg(a.symbol));
            connect(rowBtn, &QPushButton::clicked, this, [this, sym = a.symbol]() {
                followAndSelectSymbol(sym);
            });
            card->addRowWidget(rowBtn);
        }
        grpLay->addWidget(card);
        ++cardIdx;
    }
    grpLay->addStretch();
}

QString StockView::currentSymbol() const
{
    const QListWidgetItem *item = m_symbolsList->currentItem();
    return item ? item->text() : QString();
}

QStringList StockView::tickerSymbols() const
{
    QStringList symbols = m_context.stocks().watchedSymbols();
    static const char *kDefaultStream[] = {"SNTS.BRVM", "AAPL", "MSFT", "BTC-USD", "ETH-USD", "MC.PA"};
    for (const char *s : kDefaultStream) {
        const QString qs = QString::fromLatin1(s);
        if (!symbols.contains(qs, Qt::CaseInsensitive)) {
            symbols.append(qs);
        }
    }
    return symbols;
}

void StockView::preloadWatchedQuotes()
{
    for (const QString &sym : tickerSymbols()) {
        if (m_context.stocks().quotes(sym, m_timeframe).isEmpty()) {
            m_context.stocks().refresh(sym, m_timeframe);
        }
    }
}

void StockView::refreshTickerItems()
{
    if (m_ticker == nullptr) {
        return;
    }
    const QStringList symbols = tickerSymbols();

    const QString cur = m_context.stocks().displayCurrency();
    const int decimals = (cur == QStringLiteral("XOF")) ? 0 : 2;
    QList<BrokerTickerItem> items;
    items.reserve(symbols.size());

    for (const QString &sym : symbols) {
        const QList<StockQuote> list = m_context.stocks().convertedQuotes(sym, m_timeframe);
        BrokerTickerItem item;
        item.symbol = sym;
        if (list.isEmpty()) {
            item.priceText = QStringLiteral("---");
            item.hasData = false;
        } else {
            const double openVal = (list.first().open > 0.0) ? list.first().open : list.first().close;
            const double closeVal = list.last().close;
            const double pct = (openVal > 0.0) ? ((closeVal - openVal) / openVal * 100.0) : 0.0;
            item.isUp = (pct >= 0.0);
            item.hasData = true;
            item.priceText = QStringLiteral("%1 %2").arg(QString::number(closeVal, 'f', decimals), cur);
            item.changeText = QStringLiteral("%1%2 %")
                                  .arg(item.isUp ? QStringLiteral("+") : QString(),
                                       QString::number(pct, 'f', 2));
        }
        items.append(item);
    }
    m_ticker->setItems(items);
}

void StockView::displaySymbolQuotes(const QString &symbol)
{
    const QList<StockQuote> list = m_context.stocks().convertedQuotes(symbol, m_timeframe);
    const QString cur = m_context.stocks().displayCurrency();
    const bool sameSymbol = (m_lastRenderedSymbol.compare(symbol, Qt::CaseInsensitive) == 0);
    const int prevScroll = (m_table != nullptr && sameSymbol)
                               ? m_table->verticalScrollBar()->value()
                               : 0;
    m_quoteModel->setQuotes(list, true, cur);
    if (m_table != nullptr) {
        m_table->verticalScrollBar()->setValue(sameSymbol ? prevScroll : 0);
    }
    m_lastRenderedSymbol = symbol;
    updateQuoteHeader(symbol, list);

    const bool dark = (m_context.settings().themeMode() == ThemeMode::Dark);
    const bool canPatch = (m_chartSymbol.compare(symbol, Qt::CaseInsensitive) == 0
                           && m_chartTimeframe == m_timeframe
                           && m_chartStyleState == m_chartStyle
                           && m_chartDark == dark);

    if (list.isEmpty()) {
        if (m_skeletonWidget != nullptr) {
            m_skeletonWidget->setDarkMode(dark);
            m_skeletonWidget->setLoadingSymbol(symbol);
        }
        if (m_chartStack != nullptr) {
            m_chartStack->setCurrentIndex(1);
        }
        m_chart->removeAllSeries();
        for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
            m_chart->removeAxis(axis);
        }
        m_activeLineSeries = nullptr;
        m_activeCandleSeries = nullptr;
        m_activeBarAxis = nullptr;
        m_activeAxisX = nullptr;
        m_activeAxisY = nullptr;
        m_displayedQuotes.clear();
        m_chartSymbol.clear();
        return;
    }

    if (m_chartStack != nullptr) {
        m_chartStack->setCurrentIndex(0);
    }
    if (m_chartStyle == StockChartStyle::Candlestick) {
        m_chart->setAnimationOptions(QtCharts::QChart::NoAnimation);
        renderCandlestickChart(list, dark, canPatch);
    } else {
        m_chart->setAnimationOptions(QtCharts::QChart::SeriesAnimations);
        renderLineChart(list, dark, canPatch);
    }
    m_chartSymbol = symbol;
    m_chartTimeframe = m_timeframe;
    m_chartStyleState = m_chartStyle;
    m_chartDark = dark;
}

void StockView::updateQuoteHeader(const QString &symbol, const QList<StockQuote> &list)
{
    m_symbolHeaderLabel->setText(symbol);
    const QString cur = m_context.stocks().displayCurrency();
    const int decimals = (cur == QStringLiteral("XOF")) ? 0 : 2;

    if (list.isEmpty()) {
        m_lastDisplayedPrice = 0.0;
        m_priceLabel->setText(QStringLiteral("-"));
        m_pairEquivLabel->setVisible(false);
        m_cryptoConvCard->setVisible(false);
        m_changePill->setText(QStringLiteral("-"));
        m_changePill->setProperty("badge", QStringLiteral("neutral"));
        m_changePill->style()->unpolish(m_changePill);
        m_changePill->style()->polish(m_changePill);
        return;
    }

    const double firstOpen = (list.first().open > 0.0) ? list.first().open : list.first().close;
    const double lastClose = list.last().close;
    m_lastDisplayedPrice = lastClose;
    const double pct = (firstOpen > 0.0) ? ((lastClose - firstOpen) / firstOpen * 100.0) : 0.0;
    const QString sign = (pct >= 0.0) ? QStringLiteral("+") : QString();

    m_priceLabel->setText(QStringLiteral("%1 %2").arg(QString::number(lastClose, 'f', decimals), cur));

    const bool isCrypto = symbol.contains(QStringLiteral("-USD"), Qt::CaseInsensitive);
    m_cryptoConvCard->setVisible(isCrypto || m_marketFilterCombo->currentData().toString().startsWith(QStringLiteral("Crypto")));
    if (isCrypto) {
        const double rateUsd = m_context.stocks().conversionRate(cur, QStringLiteral("USD"));
        const double rateXof = m_context.stocks().conversionRate(cur, QStringLiteral("XOF"));
        const QString altTxt = (cur == QStringLiteral("XOF"))
                                   ? QStringLiteral("~ %1 USD").arg(QString::number(lastClose * rateUsd, 'f', 2))
                                   : QStringLiteral("~ %1 XOF").arg(QString::number(lastClose * rateXof, 'f', 0));
        m_pairEquivLabel->setText(altTxt);
        m_pairEquivLabel->setVisible(true);
    } else {
        m_pairEquivLabel->setVisible(false);
    }
    updateCryptoConverter(lastClose);
    checkPriceAlert(symbol, lastClose);
    m_changePill->setText(QStringLiteral("%1%2 %").arg(sign, QString::number(pct, 'f', 2)));
    m_changePill->setProperty("badge", pct >= 0.0 ? QStringLiteral("up") : QStringLiteral("down"));
    m_changePill->style()->unpolish(m_changePill);
    m_changePill->style()->polish(m_changePill);

    m_statusLabel->setText(
        QStringLiteral("%1 points | Devise : %2 | Seance : %3 (%4 %2) | Maj : %5")
            .arg(list.size())
            .arg(cur)
            .arg(formatAxisLabel(list.last()))
            .arg(QString::number(lastClose, 'f', decimals))
            .arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss"))));
}

void StockView::updateCryptoConverter(double currentUnitPrice)
{
    if (m_convResultLabel == nullptr || m_convXofSpin == nullptr) {
        return;
    }
    const QString sym = currentSymbol();
    const QString cur = m_context.stocks().displayCurrency();
    const double xofPrice = currentUnitPrice * m_context.stocks().conversionRate(cur, QStringLiteral("XOF"));
    if (xofPrice <= 0.0) {
        m_convResultLabel->setText(QStringLiteral("= -"));
        return;
    }
    const double qty = m_convXofSpin->value() / xofPrice;
    m_convResultLabel->setText(QStringLiteral("= %1 %2").arg(QString::number(qty, 'f', 6), sym));
}

void StockView::checkPriceAlert(const QString &symbol, double currentPrice)
{
    if (!m_priceAlerts.contains(symbol)) {
        return;
    }
    const double target = m_priceAlerts.value(symbol);
    if (target > 0.0 && currentPrice >= target) {
        m_priceAlerts.remove(symbol);
        m_context.pushNotification(
            QStringLiteral("Alerte cours atteinte : %1").arg(symbol),
            QStringLiteral("Le cours (%1 %2) a franchi votre seuil cible de %3.")
                .arg(QString::number(currentPrice, 'f', 2), m_context.stocks().displayCurrency(), QString::number(target, 'f', 2)),
            false);
    }
}

void StockView::populateDivisionAxis(QtCharts::QCategoryAxis *axisX,
                                     const QList<StockQuote> &points,
                                     double minX,
                                     double maxX,
                                     const QColor &labelCol,
                                     const QColor &gridCol) const
{
    if (axisX == nullptr || points.isEmpty()) {
        return;
    }
    const QStringList existing = axisX->categoriesLabels();
    for (const QString &lbl : existing) {
        axisX->remove(lbl);
    }
    axisX->setLabelsPosition(QtCharts::QCategoryAxis::AxisLabelsPositionOnValue);
    axisX->setLabelsFont(QFont(QStringLiteral("IBM Plex Mono"), 8));
    axisX->setStartValue(minX);
    axisX->setRange(minX, maxX);
    axisX->setLabelsColor(labelCol);
    axisX->setGridLineColor(gridCol);
    axisX->setLinePenColor(gridCol);

    const int n = points.size();
    const int divCount = qMin(5, qMax(1, n - 1));
    const int step = qMax(1, (n - 1) / divCount);
    QString lastLabel;
    int lastIdx = -1;

    for (int i = 0; i < n; i += step) {
        if (n > 1 && i > 0 && (n - 1 - i) < qMax(1, step / 2)) {
            continue;
        }
        const QString lbl = formatAxisLabel(points.at(i));
        if (lbl != lastLabel) {
            axisX->append(lbl, static_cast<qreal>(i));
            lastLabel = lbl;
            lastIdx = i;
        }
    }
    if (n > 1 && lastIdx != (n - 1)) {
        const QString endLbl = formatAxisLabel(points.last());
        if (endLbl != lastLabel) {
            axisX->append(endLbl, static_cast<qreal>(n - 1));
        }
    }
}

void StockView::renderLineChart(const QList<StockQuote> &list, bool dark, bool canPatch)
{
    const QColor labelCol = dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#71717A"));
    const QColor gridCol = dark ? QColor(QStringLiteral("#1F2937")) : QColor(QStringLiteral("#E4E4E7"));

    m_displayedQuotes = list;
    QVector<QPointF> pts;
    pts.reserve(list.size());
    double minClose = list.first().close;
    double maxClose = list.first().close;
    for (int i = 0; i < list.size(); ++i) {
        const double v = list.at(i).close;
        pts.append(QPointF(i, v));
        minClose = qMin(minClose, v);
        maxClose = qMax(maxClose, v);
    }
    const double pad = (maxClose == minClose) ? 2.0 : ((maxClose - minClose) * 0.12);
    const double maxX = list.size() > 1 ? static_cast<double>(list.size() - 1) : 1.0;

    if (canPatch && m_activeLineSeries != nullptr && m_activeAxisX != nullptr && m_activeAxisY != nullptr) {
        m_activeLineSeries->replace(pts);
        m_activeAxisY->setRange(minClose - pad, maxClose + pad);
        populateDivisionAxis(m_activeAxisX, list, 0.0, maxX, labelCol, gridCol);
        return;
    }

    m_chart->removeAllSeries();
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        m_chart->removeAxis(axis);
    }
    m_activeCandleSeries = nullptr;
    m_activeBarAxis = nullptr;

    const bool isUp = (list.last().close >= list.first().close);
    const QColor trendCol = isUp
                                ? QColor(dark ? QStringLiteral("#34D399") : QStringLiteral("#059669"))
                                : QColor(dark ? QStringLiteral("#F87171") : QColor(QStringLiteral("#DC2626")));

    m_activeLineSeries = new QtCharts::QLineSeries(m_chart);
    m_activeLineSeries->replace(pts);
    m_activeAxisX = new QtCharts::QCategoryAxis(m_chart);
    m_activeAxisY = new QtCharts::QValueAxis(m_chart);

    connect(m_activeLineSeries, &QtCharts::QLineSeries::hovered, this,
            [this](const QPointF &pt, bool state) {
                if (!state || m_displayedQuotes.isEmpty()) {
                    return;
                }
                const QString cur = m_context.stocks().displayCurrency();
                const int decimals = (cur == QStringLiteral("XOF")) ? 0 : 2;
                const int idx = qBound(0, qRound(pt.x()), m_displayedQuotes.size() - 1);
                const StockQuote &q = m_displayedQuotes.at(idx);
                m_statusLabel->setText(
                    QStringLiteral("%1 | Cours : %2 %3 (Ouv : %4, Haut : %5, Bas : %6)")
                        .arg(formatAxisLabel(q))
                        .arg(QString::number(q.close, 'f', decimals), cur)
                        .arg(QString::number(q.open, 'f', decimals))
                        .arg(QString::number(q.high, 'f', decimals))
                        .arg(QString::number(q.low, 'f', decimals)));
            });

    auto *areaSeries = new QtCharts::QAreaSeries(m_activeLineSeries);
    areaSeries->setPen(QPen(trendCol, 2.3));
    QLinearGradient fillGrad(0, 0, 0, 1);
    fillGrad.setCoordinateMode(QGradient::ObjectBoundingMode);
    QColor topFill = trendCol;
    topFill.setAlpha(70);
    QColor botFill = trendCol;
    botFill.setAlpha(4);
    fillGrad.setColorAt(0.0, topFill);
    fillGrad.setColorAt(1.0, botFill);
    areaSeries->setBrush(fillGrad);

    populateDivisionAxis(m_activeAxisX, list, 0.0, maxX, labelCol, gridCol);
    m_activeAxisY->setRange(minClose - pad, maxClose + pad);
    m_activeAxisY->setLabelsColor(labelCol);
    m_activeAxisY->setGridLineColor(gridCol);
    m_activeAxisY->setLinePenColor(gridCol);

    m_chart->addSeries(areaSeries);
    m_chart->addAxis(m_activeAxisX, Qt::AlignBottom);
    m_chart->addAxis(m_activeAxisY, Qt::AlignLeft);
    areaSeries->attachAxis(m_activeAxisX);
    areaSeries->attachAxis(m_activeAxisY);
}

void StockView::renderCandlestickChart(const QList<StockQuote> &list, bool dark, bool canPatch)
{
    const QColor labelCol = dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#71717A"));
    const QColor gridCol = dark ? QColor(QStringLiteral("#1F2937")) : QColor(QStringLiteral("#E4E4E7"));
    const QColor upCol(dark ? QColor(QStringLiteral("#34D399")) : QColor(QStringLiteral("#10B981")));
    const QColor downCol(dark ? QColor(QStringLiteral("#F87171")) : QColor(QStringLiteral("#EF4444")));

    const QList<StockQuote> candles = bucketCandles(list, 36);
    m_displayedQuotes = candles;

    double minLow = candles.first().low;
    double maxHigh = candles.first().high;
    for (const StockQuote &q : candles) {
        minLow = qMin(minLow, q.low);
        maxHigh = qMax(maxHigh, q.high);
    }
    const double pad = (maxHigh == minLow) ? 2.0 : ((maxHigh - minLow) * 0.12);
    const double minX = -0.6;
    const double maxX = static_cast<double>(candles.size()) - 0.4;

    if (canPatch && m_activeCandleSeries != nullptr && m_activeBarAxis != nullptr
        && m_activeAxisX != nullptr && m_activeAxisY != nullptr) {
        const QList<QtCharts::QCandlestickSet *> existing = m_activeCandleSeries->sets();
        if (existing.size() == candles.size()) {
            for (int i = 0; i < candles.size(); ++i) {
                const StockQuote &q = candles.at(i);
                QtCharts::QCandlestickSet *s = existing.at(i);
                s->setOpen(q.open);
                s->setHigh(q.high);
                s->setLow(q.low);
                s->setClose(q.close);
            }
            m_activeAxisY->setRange(minLow - pad, maxHigh + pad);
            populateDivisionAxis(m_activeAxisX, candles, minX, maxX, labelCol, gridCol);
            return;
        }
    }

    m_chart->removeAllSeries();
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        m_chart->removeAxis(axis);
    }
    m_activeLineSeries = nullptr;

    m_activeCandleSeries = new QtCharts::QCandlestickSeries(m_chart);
    m_activeCandleSeries->setIncreasingColor(upCol);
    m_activeCandleSeries->setDecreasingColor(downCol);
    m_activeCandleSeries->setBodyOutlineVisible(false);
    m_activeCandleSeries->setCapsVisible(false);
    m_activeCandleSeries->setBodyWidth(0.62);
    m_activeCandleSeries->setPen(QPen(dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#64748B")), 1.2));

    QStringList barCats;
    barCats.reserve(candles.size());
    for (int i = 0; i < candles.size(); ++i) {
        const StockQuote &q = candles.at(i);
        auto *set = new QtCharts::QCandlestickSet(q.open, q.high, q.low, q.close, i, m_activeCandleSeries);
        connect(set, &QtCharts::QCandlestickSet::hovered, this, [this, i](bool on) {
            if (!on || i < 0 || i >= m_displayedQuotes.size()) {
                return;
            }
            const StockQuote &cq = m_displayedQuotes.at(i);
            const QString cur = m_context.stocks().displayCurrency();
            const int decimals = (cur == QStringLiteral("XOF")) ? 0 : 2;
            m_statusLabel->setText(
                QStringLiteral("%1 (%2) | Ouv : %3 | Haut : %4 | Bas : %5 | Clot : %6")
                    .arg(formatAxisLabel(cq), cur)
                    .arg(QString::number(cq.open, 'f', decimals))
                    .arg(QString::number(cq.high, 'f', decimals))
                    .arg(QString::number(cq.low, 'f', decimals))
                    .arg(QString::number(cq.close, 'f', decimals)));
        });
        m_activeCandleSeries->append(set);
        barCats.append(QString::number(i));
    }

    m_activeBarAxis = new QtCharts::QBarCategoryAxis(m_chart);
    m_activeBarAxis->append(barCats);
    m_activeBarAxis->setVisible(false);

    m_activeAxisX = new QtCharts::QCategoryAxis(m_chart);
    populateDivisionAxis(m_activeAxisX, candles, minX, maxX, labelCol, gridCol);
    m_activeAxisX->setGridLineVisible(false);
    m_activeAxisY = new QtCharts::QValueAxis(m_chart);
    m_activeAxisY->setRange(minLow - pad, maxHigh + pad);
    m_activeAxisY->setLabelsColor(labelCol);
    m_activeAxisY->setGridLineColor(gridCol);
    m_activeAxisY->setLinePenColor(gridCol);
    m_chart->addSeries(m_activeCandleSeries);
    m_chart->addAxis(m_activeBarAxis, Qt::AlignBottom);
    m_chart->addAxis(m_activeAxisX, Qt::AlignBottom);
    m_chart->addAxis(m_activeAxisY, Qt::AlignLeft);
    m_activeCandleSeries->attachAxis(m_activeBarAxis);
    m_activeCandleSeries->attachAxis(m_activeAxisY);
}

QString StockView::formatAxisLabel(const StockQuote &q) const
{
    if (!q.timestamp.isValid()) {
        return q.date.toString(QStringLiteral("dd/MM/yy"));
    }
    switch (m_timeframe) {
    case StockTimeframe::Hour1:
    case StockTimeframe::Hours24:
        return q.timestamp.toString(QStringLiteral("HH:mm"));
    case StockTimeframe::Week1:
    case StockTimeframe::Days14:
        return q.timestamp.toString(QStringLiteral("dd/MM HH:mm"));
    case StockTimeframe::Days30:
    case StockTimeframe::Year1:
        return q.timestamp.toString(QStringLiteral("dd/MM/yy"));
    case StockTimeframe::Years5:
    case StockTimeframe::Max:
        return q.timestamp.toString(QStringLiteral("MM/yyyy"));
    }
    return q.date.toString(QStringLiteral("dd/MM/yy"));
}
