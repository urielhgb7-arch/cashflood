/**
 * @file HttpQuoteProvider.h
 * @brief Fournisseur HTTP asynchrone de cotations boursières réelles OHLC via Yahoo Finance (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H
#define CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H

#include "services/IQuoteProvider.h"

#include <QByteArray>

class QNetworkAccessManager;

/**
 * @brief Récupère de vraies cotations OHLC depuis l'API publique Yahoo Finance
 *        sur les 8 horizons (1h à Max). Utilise QNetworkAccessManager lorsque Qt SSL est actif,
 *        ou un repli asynchrone via curl système (Schannel) sous Windows Qt 5.12.
 */
class HttpQuoteProvider : public IQuoteProvider
{
    Q_OBJECT

public:
    explicit HttpQuoteProvider(QObject *parent = nullptr);

    void request(const QString &symbol,
                 StockTimeframe timeframe = StockTimeframe::Days30,
                 const QDate &from = QDate(),
                 const QDate &to = QDate()) override;

    /**
     * @brief Analyse une réponse JSON Yahoo Finance (/v8/finance/chart/) en liste de StockQuote OHLC
     *        et applique le découpage temporel exact pour les horizons courts (1h, 24h, 14j).
     */
    static QList<StockQuote> parseYahooChartJson(const QByteArray &payload,
                                                 const QString &fallbackSymbol,
                                                 StockTimeframe timeframe = StockTimeframe::Days30,
                                                 const QDate &from = QDate(),
                                                 const QDate &to = QDate());

private:
    void requestViaCurl(const QString &cleanSymbol,
                        StockTimeframe timeframe,
                        const QUrl &url,
                        const QDate &from,
                        const QDate &to);

    QNetworkAccessManager *m_network = nullptr;
};

#endif // CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H
