/**
 * @file StockService.h
 * @brief Service de suivi boursier : catalogue de marché, BRVM, multi-horizons et conversion de devises (B7).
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
 * @brief Gère la liste de valeurs suivies, le catalogue des actifs, la conversion de devise (XOF/EUR/USD)
 *        et le repli hors ligne.
 */
class StockService : public QObject
{
    Q_OBJECT

public:
    StockService(IQuoteProvider *provider,
                 SettingsService *settingsService = nullptr,
                 QObject *parent = nullptr);

    void refresh(const QString &symbol, StockTimeframe timeframe = StockTimeframe::Days30);
    void refreshFxRates();
    void reloadWatchedSymbols();

    QList<StockQuote> quotes(const QString &symbol,
                             StockTimeframe timeframe = StockTimeframe::Days30) const;

    /**
     * @brief Renvoie les cotations converties dans displayCurrency().
     */
    QList<StockQuote> convertedQuotes(const QString &symbol,
                                      StockTimeframe timeframe = StockTimeframe::Days30) const;

    QString displayCurrency() const;
    void setDisplayCurrency(const QString &currency);
    double conversionRate(const QString &fromCurrency, const QString &toCurrency) const;

    QStringList watchedSymbols() const;
    bool addSymbol(const QString &symbol);
    bool removeSymbol(const QString &symbol);

    /**
     * @brief Renvoie le catalogue des produits et actions disponibles (US, Europe, BRVM, Crypto).
     */
    static QList<MarketAsset> marketCatalog();

signals:
    void quotesUpdated(const QString &symbol, StockTimeframe timeframe);
    void refreshFailed(const QString &symbol, StockTimeframe timeframe, const QString &message);
    void displayCurrencyChanged(const QString &currency);
    void fxRatesUpdated();

private:
    using CacheKey = QPair<QString, int>;

    void saveWatchedSymbols(const QStringList &symbols);
    void removeCacheForSymbol(const QString &cleanSymbol);

    IQuoteProvider *m_provider = nullptr;
    FileQuoteProvider *m_fallbackProvider = nullptr;
    SettingsService *m_settingsService = nullptr;
    QStringList m_watchedSymbols;
    QMap<CacheKey, QList<StockQuote>> m_cache;
    QString m_displayCurrency = QStringLiteral("XOF");
    double m_usdPerEur = 1.09;
    double m_xofPerUsd = 601.0;
};

#endif // CASHFLOOD_SERVICES_STOCKSERVICE_H
