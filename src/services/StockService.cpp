/**
 * @file StockService.cpp
 * @brief Implémentation du suivi des valeurs boursières multi-horizons (B7).
 * @author Groupe 08
 */

#include "services/StockService.h"

#include "services/FileQuoteProvider.h"
#include "services/IQuoteProvider.h"
#include "services/SettingsService.h"

namespace {

const QString kKeyWatchedSymbols = QStringLiteral("watched_symbols");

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
                    m_cache.insert(CacheKey(clean, static_cast<int>(timeframe)), list);
                    emit quotesUpdated(clean, timeframe);
                });
        connect(m_provider,
                &IQuoteProvider::failed,
                this,
                [this](const QString &symbol, StockTimeframe timeframe, const QString &message) {
                    // Repli automatique sur les cotations locales si le fournisseur principal échoue
                    if (m_provider != m_fallbackProvider) {
                        m_fallbackProvider->request(symbol, timeframe);
                    }
                    emit refreshFailed(symbol.toUpper(), timeframe, message);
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
    }
    if (m_watchedSymbols.isEmpty()) {
        m_watchedSymbols = QStringList{
            QStringLiteral("AAPL"), QStringLiteral("MSFT"), QStringLiteral("GOOG")};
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

QList<StockQuote> StockService::quotes(const QString &symbol, StockTimeframe timeframe) const
{
    return m_cache.value(CacheKey(symbol.trimmed().toUpper(), static_cast<int>(timeframe)));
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
