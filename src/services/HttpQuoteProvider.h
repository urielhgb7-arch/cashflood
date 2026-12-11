/**
 * @file HttpQuoteProvider.h
 * @brief Fournisseur HTTP asynchrone de cotations réelles Yahoo Finance et BRVM (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H
#define CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H

#include "services/IQuoteProvider.h"

#include <QByteArray>
#include <QPair>
#include <QSet>

class QNetworkAccessManager;

/**
 * @brief Récupère de vraies cotations OHLC depuis Yahoo Finance (actions mondiales, indices,
 *        crypto, devises) et depuis RichBourse/BRVM pour les valeurs *.BRVM en XOF.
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
     * @brief Analyse une réponse JSON Yahoo Finance (/v8/finance/chart/) en liste de StockQuote OHLC.
     */
    static QList<StockQuote> parseYahooChartJson(const QByteArray &payload,
                                                 const QString &fallbackSymbol,
                                                 StockTimeframe timeframe = StockTimeframe::Days30,
                                                 const QDate &from = QDate(),
                                                 const QDate &to = QDate());

    /**
     * @brief Analyse une page HTML RichBourse (/common/mouvements/index/<CODE>) en cotations XOF réelles.
     */
    static QList<StockQuote> parseRichBourseHtml(const QByteArray &payload,
                                                 const QString &symbol,
                                                 StockTimeframe timeframe = StockTimeframe::Days30);

private:
    void requestViaCurl(const QString &cleanSymbol,
                        StockTimeframe timeframe,
                        const QUrl &url,
                        bool isBrvm,
                        const QDate &from,
                        const QDate &to);

    QNetworkAccessManager *m_network = nullptr;
    QSet<QPair<QString, int>> m_inFlight;
};

#endif // CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H
