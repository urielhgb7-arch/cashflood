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

#include <QtCharts/QAreaSeries>
#include <QtCharts/QBarCategoryAxis>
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
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLinearGradient>
#include <QLineEdit>
#include <QListWidget>
#include <QMimeData>
#include <QPainter>
#include <QPen>
#include <QPushButton>
#include <QShowEvent>
#include <QStyle>
#include <QTableView>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>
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

    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(m_symbolEdit);
    headerRow->addWidget(addBtn);
    headerRow->addWidget(simBtn);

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

    auto *catLabel = new QLabel(QStringLiteral("CATALOGUE DU MARCHÉ (GLISSER)"), catalogCard);
    catLabel->setProperty("kpiTitle", true);

    m_catalogSearch = new QLineEdit(catalogCard);
    m_catalogSearch->setPlaceholderText(QStringLiteral("Filtrer (Sonatel, Apple, BRVM...)"));

    m_marketFilterCombo = new QComboBox(catalogCard);
    m_marketFilterCombo->addItem(QStringLiteral("Tous les marchés"), QString());
    m_marketFilterCombo->addItem(QStringLiteral("BRVM (UEMOA - XOF)"), QStringLiteral("BRVM"));
    m_marketFilterCombo->addItem(QStringLiteral("Actions US (USD)"), QStringLiteral("US"));
    m_marketFilterCombo->addItem(QStringLiteral("Actions Europe (EUR)"), QStringLiteral("Europe"));
    m_marketFilterCombo->addItem(QStringLiteral("Crypto & Indices"), QStringLiteral("Crypto & Indices"));

    m_catalogList = new MarketCatalogList(catalogCard);
    m_catalogList->setStyleSheet(QStringLiteral("border: none; background: transparent;"));
    m_catalogList->setMouseTracking(true);
    m_catalogList->viewport()->setMouseTracking(true);
    m_catalogList->setCursor(Qt::OpenHandCursor);

    catLay->addWidget(catLabel);
    catLay->addWidget(m_catalogSearch);
    catLay->addWidget(m_marketFilterCombo);
    catLay->addWidget(m_catalogList, 1);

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
    m_liveBtn->setToolTip(QStringLiteral("Actualisation automatique toutes les 8 secondes"));

    topBar->addWidget(m_symbolHeaderLabel);
    topBar->addWidget(m_priceLabel);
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
    m_chart->setMargins(QMargins(4, 6, 4, 4));
    m_chartView = new QtCharts::QChartView(m_chart, chartCard);
    m_chartView->setRenderHint(QPainter::Antialiasing, true);
    m_chartView->setStyleSheet(QStringLiteral("background: transparent; border: none;"));

    m_statusLabel = new QLabel(QStringLiteral("Survolez les bougies pour inspecter une séance."), chartCard);
    m_statusLabel->setProperty("muted", true);

    chartCardLay->addLayout(topBar);
    chartCardLay->addLayout(tfBar);
    chartCardLay->addWidget(m_chartView, 1);
    chartCardLay->addWidget(m_statusLabel);

    m_quoteModel = new QuoteTableModel(this);
    m_table = new QTableView(this);
    m_table->setModel(m_quoteModel);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->setCursor(Qt::PointingHandCursor);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(32);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setMaximumHeight(185);
    m_table->setVisible(false);

    rightPane->addWidget(chartCard, 1);
    rightPane->addWidget(m_table);

    body->addLayout(leftColumn);
    body->addLayout(rightPane, 1);

    layout->addLayout(headerRow);
    layout->addLayout(body, 1);

    connect(addBtn, &QPushButton::clicked, this, &StockView::onAddSymbol);
    connect(simBtn, &QPushButton::clicked, this, &StockView::openSimulatorRequested);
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
        const QString sym = currentSymbol();
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
        }
    });

    connect(m_toggleTableBtn, &QPushButton::toggled, this, [this](bool visible) {
        m_table->setVisible(visible);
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
        if (!m_context.stocks().quotes(sym, m_timeframe).isEmpty()) {
            displaySymbolQuotes(sym);
        }
        m_statusLabel->setText(QStringLiteral("Actualisation en direct de %1...").arg(sym));
        m_context.stocks().refresh(sym, m_timeframe);
    });

    connect(m_symbolsList, &QListWidget::currentTextChanged, this, [this](const QString &sym) {
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
            m_context.stocks().refresh(sym, m_timeframe);
        }
    });

    m_liveTimer = new QTimer(this);
    m_liveTimer->setInterval(8000);
    connect(m_liveTimer, &QTimer::timeout, this, &StockView::onLiveTick);
    connect(m_liveBtn, &QPushButton::toggled, this, [this](bool enabled) {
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
        const QString sym = currentSymbol();
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
        }
    });
    connect(&m_context.settings(), &SettingsService::themeModeChanged, this, [this]() {
        const QString sym = currentSymbol();
        if (!sym.isEmpty()) {
            displaySymbolQuotes(sym);
        }
    });

    populateMarketCatalog();
    reloadSymbolsList();
    m_context.stocks().refreshFxRates();
    m_liveTimer->start();
}

void StockView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    onLiveTick();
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
    if (m_liveTickCount % 4 == 0) {
        m_context.stocks().refreshFxRates();
    }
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
    if (timeframe == m_timeframe && currentSymbol().compare(symbol, Qt::CaseInsensitive) == 0) {
        displaySymbolQuotes(symbol);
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
    for (const MarketAsset &asset : StockService::marketCatalog()) {
        if (!marketFilter.isEmpty() && asset.market != marketFilter) {
            continue;
        }
        if (!query.isEmpty()
            && !asset.symbol.contains(query, Qt::CaseInsensitive)
            && !asset.name.contains(query, Qt::CaseInsensitive)
            && !asset.market.contains(query, Qt::CaseInsensitive)) {
            continue;
        }

        auto *item = new QListWidgetItem(
            QStringLiteral("%1 - %2 (%3)").arg(asset.symbol, asset.name, asset.currency),
            m_catalogList);
        item->setData(Qt::UserRole, asset.symbol);
        item->setToolTip(QStringLiteral("Glissez vers 'Mes valeurs suivies' ou double-cliquez pour suivre"));
    }
}

QString StockView::currentSymbol() const
{
    const QListWidgetItem *item = m_symbolsList->currentItem();
    return item ? item->text() : QString();
}

void StockView::displaySymbolQuotes(const QString &symbol)
{
    const QList<StockQuote> list = m_context.stocks().convertedQuotes(symbol, m_timeframe);
    m_quoteModel->setQuotes(list);
    updateQuoteHeader(symbol, list);

    const bool dark = (m_context.settings().themeMode() == ThemeMode::Dark);
    m_chart->removeAllSeries();
    for (QtCharts::QAbstractAxis *axis : m_chart->axes()) {
        m_chart->removeAxis(axis);
    }

    if (list.isEmpty()) {
        return;
    }

    if (m_chartStyle == StockChartStyle::Candlestick) {
        renderCandlestickChart(list, dark);
    } else {
        renderLineChart(list, dark);
    }
}

void StockView::updateQuoteHeader(const QString &symbol, const QList<StockQuote> &list)
{
    m_symbolHeaderLabel->setText(symbol);
    const QString cur = m_context.stocks().displayCurrency();
    const int decimals = (cur == QStringLiteral("XOF")) ? 0 : 2;

    if (list.isEmpty()) {
        m_priceLabel->setText(QStringLiteral("-"));
        m_changePill->setText(QStringLiteral("-"));
        m_changePill->setProperty("badge", QStringLiteral("neutral"));
        m_changePill->style()->unpolish(m_changePill);
        m_changePill->style()->polish(m_changePill);
        return;
    }

    const double firstOpen = (list.first().open > 0.0) ? list.first().open : list.first().close;
    const double lastClose = list.last().close;
    const double pct = (firstOpen > 0.0) ? ((lastClose - firstOpen) / firstOpen * 100.0) : 0.0;
    const QString sign = (pct >= 0.0) ? QStringLiteral("+") : QString();

    m_priceLabel->setText(QStringLiteral("%1 %2").arg(QString::number(lastClose, 'f', decimals), cur));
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

void StockView::renderLineChart(const QList<StockQuote> &list, bool dark)
{
    const QColor labelCol = dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#71717A"));
    const QColor gridCol = dark ? QColor(QStringLiteral("#1F2937")) : QColor(QStringLiteral("#E4E4E7"));

    const double firstVal = list.first().close;
    const double lastVal = list.last().close;
    const bool isUp = (lastVal >= firstVal);
    const QColor trendCol = isUp
                                ? QColor(dark ? QStringLiteral("#34D399") : QStringLiteral("#059669"))
                                : QColor(dark ? QStringLiteral("#F87171") : QColor(QStringLiteral("#DC2626")));

    auto *lineSeries = new QtCharts::QLineSeries(m_chart);
    auto *axisX = new QtCharts::QCategoryAxis(m_chart);
    auto *axisY = new QtCharts::QValueAxis(m_chart);

    double minClose = list.first().close;
    double maxClose = list.first().close;
    const int labelStep = qMax(1, list.size() / 6);

    for (int i = 0; i < list.size(); ++i) {
        const StockQuote &q = list.at(i);
        lineSeries->append(i, q.close);
        if (i % labelStep == 0 || i == list.size() - 1) {
            axisX->append(formatAxisLabel(q), i);
        }
        minClose = qMin(minClose, q.close);
        maxClose = qMax(maxClose, q.close);
    }

    const QString cur = m_context.stocks().displayCurrency();
    const int decimals = (cur == QStringLiteral("XOF")) ? 0 : 2;
    connect(lineSeries, &QtCharts::QLineSeries::hovered, this,
            [this, list, cur, decimals](const QPointF &pt, bool state) {
                if (!state || list.isEmpty()) {
                    return;
                }
                const int idx = qBound(0, qRound(pt.x()), list.size() - 1);
                const StockQuote &q = list.at(idx);
                m_statusLabel->setText(
                    QStringLiteral("%1 | Cours : %2 %3 (Ouv : %4, Haut : %5, Bas : %6)")
                        .arg(formatAxisLabel(q))
                        .arg(QString::number(q.close, 'f', decimals), cur)
                        .arg(QString::number(q.open, 'f', decimals))
                        .arg(QString::number(q.high, 'f', decimals))
                        .arg(QString::number(q.low, 'f', decimals)));
            });

    auto *areaSeries = new QtCharts::QAreaSeries(lineSeries);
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

    const double pad = (maxClose == minClose) ? 2.0 : ((maxClose - minClose) * 0.12);
    axisX->setRange(0, list.size() > 1 ? (list.size() - 1) : 1);
    axisY->setRange(minClose - pad, maxClose + pad);
    axisX->setLabelsColor(labelCol);
    axisX->setGridLineColor(gridCol);
    axisX->setLinePenColor(gridCol);
    axisY->setLabelsColor(labelCol);
    axisY->setGridLineColor(gridCol);
    axisY->setLinePenColor(gridCol);

    m_chart->addSeries(areaSeries);
    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    areaSeries->attachAxis(axisX);
    areaSeries->attachAxis(axisY);
}

void StockView::renderCandlestickChart(const QList<StockQuote> &list, bool dark)
{
    const QColor labelCol = dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#71717A"));
    const QColor gridCol = dark ? QColor(QStringLiteral("#1F2937")) : QColor(QStringLiteral("#E4E4E7"));
    const QColor upCol(dark ? QColor(QStringLiteral("#34D399")) : QColor(QStringLiteral("#10B981")));
    const QColor downCol(dark ? QColor(QStringLiteral("#F87171")) : QColor(QStringLiteral("#EF4444")));

    const QString cur = m_context.stocks().displayCurrency();
    const int decimals = (cur == QStringLiteral("XOF")) ? 0 : 2;
    const QList<StockQuote> candles = bucketCandles(list, 36);

    auto *series = new QtCharts::QCandlestickSeries(m_chart);
    series->setIncreasingColor(upCol);
    series->setDecreasingColor(downCol);
    series->setBodyOutlineVisible(false);
    series->setCapsVisible(false);
    series->setBodyWidth(0.62);
    series->setPen(QPen(dark ? QColor(QStringLiteral("#94A3B8")) : QColor(QStringLiteral("#64748B")), 1.2));

    QStringList categories;
    categories.reserve(candles.size());
    double minLow = candles.first().low;
    double maxHigh = candles.first().high;
    const int labelStep = qMax(1, candles.size() / 6);

    for (int i = 0; i < candles.size(); ++i) {
        const StockQuote &q = candles.at(i);
        auto *set = new QtCharts::QCandlestickSet(q.open, q.high, q.low, q.close, i, series);
        const QString timeStr = formatAxisLabel(q);
        connect(set, &QtCharts::QCandlestickSet::hovered, this, [this, q, timeStr, cur, decimals](bool on) {
            if (on) {
                m_statusLabel->setText(
                    QStringLiteral("%1 (%2) | Ouv : %3 | Haut : %4 | Bas : %5 | Clot : %6")
                        .arg(timeStr, cur)
                        .arg(QString::number(q.open, 'f', decimals))
                        .arg(QString::number(q.high, 'f', decimals))
                        .arg(QString::number(q.low, 'f', decimals))
                        .arg(QString::number(q.close, 'f', decimals)));
            }
        });
        series->append(set);

        const QString catLabel = (i % labelStep == 0 || i == candles.size() - 1)
                                     ? timeStr
                                     : QString(i + 1, QLatin1Char(' '));
        categories.append(catLabel);

        minLow = qMin(minLow, q.low);
        maxHigh = qMax(maxHigh, q.high);
    }

    auto *axisX = new QtCharts::QBarCategoryAxis(m_chart);
    axisX->append(categories);
    auto *axisY = new QtCharts::QValueAxis(m_chart);

    const double pad = (maxHigh == minLow) ? 2.0 : ((maxHigh - minLow) * 0.12);
    axisY->setRange(minLow - pad, maxHigh + pad);

    axisX->setLabelsColor(labelCol);
    axisX->setGridLineVisible(false);
    axisX->setLinePenColor(gridCol);
    axisY->setLabelsColor(labelCol);
    axisY->setGridLineColor(gridCol);
    axisY->setLinePenColor(gridCol);

    m_chart->addSeries(series);
    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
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
