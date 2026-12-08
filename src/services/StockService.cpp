/**
 * @file StockService.cpp
 * @brief Implémentation du suivi boursier BRVM + mondial, conversion FX et catalogue (B7).
 * @author Groupe 08
 */

#include "services/StockService.h"

#include "services/FileQuoteProvider.h"
#include "services/IQuoteProvider.h"
#include "services/SettingsService.h"

namespace {

const QString kKeyWatchedSymbols = QStringLiteral("watched_symbols");
const QString kKeyStockCurrency = QStringLiteral("stock_display_currency");
constexpr double kXofPerEurFixed = 655.957; // Parité fixe BCEAO EUR/XOF

} // namespace

StockService::StockService(IQuoteProvider *provider,
                           SettingsService *settingsService,
                           QObject *parent)
    : QObject(parent)
    , m_provider(provider)
    , m_fallbackProvider(new FileQuoteProvider(this))
    , m_settingsService(settingsService)
{
    reloadWatchedSymbols();

    if (m_provider != nullptr) {
        connect(m_provider,
                &IQuoteProvider::quotesReady,
                this,
                [this](const QString &symbol, StockTimeframe timeframe, const QList<StockQuote> &list) {
                    const QString clean = symbol.toUpper();

                    // Intercepte les paires de change Yahoo pour mettre à jour les taux en direct
                    if (clean == QStringLiteral("EURUSD=X") && !list.isEmpty() && list.last().close > 0.0) {
                        m_usdPerEur = list.last().close;
                        m_xofPerUsd = kXofPerEurFixed / m_usdPerEur;
                        emit fxRatesUpdated();
                        return;
                    }
                    if (clean == QStringLiteral("XOF=X") && !list.isEmpty() && list.last().close > 0.0) {
                        m_xofPerUsd = list.last().close;
                        emit fxRatesUpdated();
                        return;
                    }

                    m_cache.insert(CacheKey(clean, static_cast<int>(timeframe)), list);
                    emit quotesUpdated(clean, timeframe);
                });

        connect(m_provider,
                &IQuoteProvider::failed,
                this,
                [this](const QString &symbol, StockTimeframe timeframe, const QString &message) {
                    const QString clean = symbol.toUpper();
                    if (clean == QStringLiteral("EURUSD=X") || clean == QStringLiteral("XOF=X")) {
                        return;
                    }
                    if (m_provider != m_fallbackProvider) {
                        m_fallbackProvider->request(symbol, timeframe);
                    }
                    emit refreshFailed(clean, timeframe, message);
                });
    }

    connect(m_fallbackProvider,
            &IQuoteProvider::quotesReady,
            this,
            [this](const QString &symbol, StockTimeframe timeframe, const QList<StockQuote> &list) {
                const QString clean = symbol.toUpper();
                m_cache.insert(CacheKey(clean, static_cast<int>(timeframe)), list);
                emit quotesUpdated(clean, timeframe);
            });
}

void StockService::reloadWatchedSymbols()
{
    m_watchedSymbols.clear();
    if (m_settingsService != nullptr) {
        const QString saved = m_settingsService->value(kKeyWatchedSymbols);
        if (!saved.trimmed().isEmpty()) {
            m_watchedSymbols = saved.split(QLatin1Char(','), QString::SkipEmptyParts);
        }
        const QString savedCur = m_settingsService->value(kKeyStockCurrency);
        if (!savedCur.trimmed().isEmpty()) {
            m_displayCurrency = savedCur.trimmed().toUpper();
        }
    }
    if (m_watchedSymbols.isEmpty()) {
        m_watchedSymbols = QStringList{
            QStringLiteral("AAPL"), QStringLiteral("SNTS.BRVM"), QStringLiteral("MC.PA")};
    }
}

void StockService::refresh(const QString &symbol, StockTimeframe timeframe)
{
    const QString clean = symbol.trimmed().toUpper();
    if (clean.isEmpty()) {
        return;
    }

    if (m_provider != nullptr) {
        m_provider->request(clean, timeframe);
    } else {
        m_fallbackProvider->request(clean, timeframe);
    }
}

void StockService::refreshFxRates()
{
    if (m_provider != nullptr) {
        m_provider->request(QStringLiteral("EURUSD=X"), StockTimeframe::Days30);
        m_provider->request(QStringLiteral("XOF=X"), StockTimeframe::Days30);
    }
}

QList<StockQuote> StockService::quotes(const QString &symbol, StockTimeframe timeframe) const
{
    return m_cache.value(CacheKey(symbol.trimmed().toUpper(), static_cast<int>(timeframe)));
}

QList<StockQuote> StockService::convertedQuotes(const QString &symbol, StockTimeframe timeframe) const
{
    QList<StockQuote> list = quotes(symbol, timeframe);
    for (StockQuote &q : list) {
        const double rate = conversionRate(q.currency, m_displayCurrency);
        if (rate != 1.0) {
            q.open *= rate;
            q.high *= rate;
            q.low *= rate;
            q.close *= rate;
        }
        q.currency = m_displayCurrency;
    }
    return list;
}

QString StockService::displayCurrency() const
{
    return m_displayCurrency;
}

void StockService::setDisplayCurrency(const QString &currency)
{
    const QString clean = currency.trimmed().toUpper();
    if (clean.isEmpty() || clean == m_displayCurrency) {
        return;
    }
    m_displayCurrency = clean;
    if (m_settingsService != nullptr) {
        m_settingsService->setValue(kKeyStockCurrency, m_displayCurrency);
    }
    emit displayCurrencyChanged(m_displayCurrency);
}

double StockService::conversionRate(const QString &fromCurrency, const QString &toCurrency) const
{
    const QString from = fromCurrency.trimmed().toUpper();
    const QString to = toCurrency.trimmed().toUpper();
    if (from.isEmpty() || to.isEmpty() || from == to) {
        return 1.0;
    }

    // Conversion via USD comme devise pivot (XOF ancré sur EUR à 655.957)
    auto toUsd = [this](const QString &cur) -> double {
        if (cur == QStringLiteral("USD")) {
            return 1.0;
        }
        if (cur == QStringLiteral("EUR")) {
            return m_usdPerEur;
        }
        if (cur == QStringLiteral("XOF") || cur == QStringLiteral("FCFA")) {
            return 1.0 / m_xofPerUsd;
        }
        if (cur == QStringLiteral("GBP")) {
            return 1.26;
        }
        return 1.0;
    };

    return toUsd(from) / toUsd(to);
}

QStringList StockService::watchedSymbols() const
{
    return m_watchedSymbols;
}

bool StockService::addSymbol(const QString &symbol)
{
    const QString clean = symbol.trimmed().toUpper();
    if (clean.isEmpty() || m_watchedSymbols.contains(clean)) {
        return false;
    }
    m_watchedSymbols.append(clean);
    saveWatchedSymbols(m_watchedSymbols);
    return true;
}

bool StockService::removeSymbol(const QString &symbol)
{
    const QString clean = symbol.trimmed().toUpper();
    if (!m_watchedSymbols.removeOne(clean)) {
        return false;
    }
    removeCacheForSymbol(clean);
    saveWatchedSymbols(m_watchedSymbols);
    return true;
}

QList<MarketAsset> StockService::marketCatalog()
{
    return QList<MarketAsset>{
        // BRVM (Afrique de l'Ouest, UEMOA)
        {QStringLiteral("SNTS.BRVM"), QStringLiteral("Sonatel Sénégal"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("ORAC.BRVM"), QStringLiteral("Orange Côte d'Ivoire"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("SGBC.BRVM"), QStringLiteral("Société Générale CI"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("ETIT.BRVM"), QStringLiteral("Ecobank Transnational"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("ECOC.BRVM"), QStringLiteral("Ecobank Côte d'Ivoire"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("TTLC.BRVM"), QStringLiteral("TotalEnergies CI"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("ONTBF.BRVM"), QStringLiteral("Onatel Burkina Faso"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("BOAC.BRVM"), QStringLiteral("Bank of Africa CI"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("SIBC.BRVM"), QStringLiteral("SIB Côte d'Ivoire"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("PALC.BRVM"), QStringLiteral("Palm Côte d'Ivoire"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("BICC.BRVM"), QStringLiteral("BICICI"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        {QStringLiteral("SDSC.BRVM"), QStringLiteral("AGL / Bolloré CI"), QStringLiteral("BRVM"), QStringLiteral("XOF")},
        // Actions US (NASDAQ / NYSE)
        {QStringLiteral("AAPL"), QStringLiteral("Apple Inc."), QStringLiteral("US"), QStringLiteral("USD")},
        {QStringLiteral("MSFT"), QStringLiteral("Microsoft Corp."), QStringLiteral("US"), QStringLiteral("USD")},
        {QStringLiteral("NVDA"), QStringLiteral("NVIDIA Corp."), QStringLiteral("US"), QStringLiteral("USD")},
        {QStringLiteral("GOOG"), QStringLiteral("Alphabet Inc."), QStringLiteral("US"), QStringLiteral("USD")},
        {QStringLiteral("AMZN"), QStringLiteral("Amazon.com"), QStringLiteral("US"), QStringLiteral("USD")},
        {QStringLiteral("META"), QStringLiteral("Meta Platforms"), QStringLiteral("US"), QStringLiteral("USD")},
        {QStringLiteral("TSLA"), QStringLiteral("Tesla Inc."), QStringLiteral("US"), QStringLiteral("USD")},
        // Actions Europe (Euronext)
        {QStringLiteral("MC.PA"), QStringLiteral("LVMH"), QStringLiteral("Europe"), QStringLiteral("EUR")},
        {QStringLiteral("AIR.PA"), QStringLiteral("Airbus"), QStringLiteral("Europe"), QStringLiteral("EUR")},
        {QStringLiteral("TTE.PA"), QStringLiteral("TotalEnergies SE"), QStringLiteral("Europe"), QStringLiteral("EUR")},
        {QStringLiteral("BNP.PA"), QStringLiteral("BNP Paribas"), QStringLiteral("Europe"), QStringLiteral("EUR")},
        {QStringLiteral("OR.PA"), QStringLiteral("L'Oréal"), QStringLiteral("Europe"), QStringLiteral("EUR")},
        // Indices & Matieres
        {QStringLiteral("^GSPC"), QStringLiteral("Indice S&P 500"), QStringLiteral("Indices & Or"), QStringLiteral("USD")},
        {QStringLiteral("^FCHI"), QStringLiteral("Indice CAC 40"), QStringLiteral("Indices & Or"), QStringLiteral("EUR")},
        {QStringLiteral("GC=F"), QStringLiteral("Or (Once)"), QStringLiteral("Indices & Or"), QStringLiteral("USD")},
        // Crypto - Majeurs
        {QStringLiteral("BTC-USD"), QStringLiteral("Bitcoin (BTC)"), QStringLiteral("Crypto - Majeurs"), QStringLiteral("USD")},
        {QStringLiteral("ETH-USD"), QStringLiteral("Ethereum (ETH)"), QStringLiteral("Crypto - Majeurs"), QStringLiteral("USD")},
        {QStringLiteral("SOL-USD"), QStringLiteral("Solana (SOL)"), QStringLiteral("Crypto - Majeurs"), QStringLiteral("USD")},
        {QStringLiteral("BNB-USD"), QStringLiteral("BNB Chain (BNB)"), QStringLiteral("Crypto - Majeurs"), QStringLiteral("USD")},
        // Crypto - Stablecoins & Altcoins
        {QStringLiteral("USDT-USD"), QStringLiteral("Tether (USDT)"), QStringLiteral("Crypto - Stablecoins"), QStringLiteral("USD")},
        {QStringLiteral("USDC-USD"), QStringLiteral("USD Coin (USDC)"), QStringLiteral("Crypto - Stablecoins"), QStringLiteral("USD")},
        {QStringLiteral("XRP-USD"), QStringLiteral("Ripple (XRP)"), QStringLiteral("Crypto - Stablecoins"), QStringLiteral("USD")}
    };
}

void StockService::saveWatchedSymbols(const QStringList &symbols)
{
    if (m_settingsService != nullptr) {
        m_settingsService->setValue(kKeyWatchedSymbols, symbols.join(QLatin1Char(',')));
    }
}

void StockService::removeCacheForSymbol(const QString &cleanSymbol)
{
    const QList<CacheKey> keys = m_cache.keys();
    for (const CacheKey &key : keys) {
        if (key.first == cleanSymbol) {
            m_cache.remove(key);
        }
    }
}
