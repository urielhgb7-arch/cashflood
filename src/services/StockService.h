/**
 * @file StockService.h
 * @brief Service de suivi des valeurs boursières multi-horizons avec repli hors ligne (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_STOCKSERVICE_H
#define CASHFLOOD_SERVICES_STOCKSERVICE_H

#include "models/StockQuote.h"

#include <QList>
#include <QMap>
#include <QObject>
#include <QPair>
#include <QString>
#include <QStringList>

class FileQuoteProvider;
class IQuoteProvider;
class SettingsService;

/**
 * @brief Gère la liste de valeurs suivies, le cache par (symbole, horizon) et le repli local.
 */
class StockService : public QObject
{
    Q_OBJECT

public:
    StockService(IQuoteProvider *provider,
                 SettingsService *settingsService = nullptr,
                 QObject *parent = nullptr);

    void refresh(const QString &symbol, StockTimeframe timeframe = StockTimeframe::Days30);
    void reloadWatchedSymbols();
    QList<StockQuote> quotes(const QString &symbol,
                             StockTimeframe timeframe = StockTimeframe::Days30) const;
    QStringList watchedSymbols() const;
    bool addSymbol(const QString &symbol);
    bool removeSymbol(const QString &symbol);

signals:
    void quotesUpdated(const QString &symbol, StockTimeframe timeframe);
    void refreshFailed(const QString &symbol, StockTimeframe timeframe, const QString &message);

private:
    using CacheKey = QPair<QString, int>;

    void saveWatchedSymbols(const QStringList &symbols);
    void removeCacheForSymbol(const QString &cleanSymbol);

    IQuoteProvider *m_provider = nullptr;
    FileQuoteProvider *m_fallbackProvider = nullptr;
    SettingsService *m_settingsService = nullptr;
    QStringList m_watchedSymbols;
    QMap<CacheKey, QList<StockQuote>> m_cache;
};

#endif // CASHFLOOD_SERVICES_STOCKSERVICE_H
