/**
 * @file HttpQuoteProvider.h
 * @brief Fournisseur HTTP asynchrone de cotations boursières réelles via Yahoo Finance (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H
#define CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H

#include "services/IQuoteProvider.h"

#include <QByteArray>

class QNetworkAccessManager;

/**
 * @brief Récupère de vraies cotations journalières depuis l'API publique Yahoo Finance
 *        (sans clé API). Utilise QNetworkAccessManager lorsque Qt SSL est actif, ou un
 *        repli asynchrone via curl système (Schannel) sous Windows Qt 5.12 sans OpenSSL 1.1.
 */
class HttpQuoteProvider : public IQuoteProvider
{
    Q_OBJECT

public:
    explicit HttpQuoteProvider(QObject *parent = nullptr);

    void request(const QString &symbol, const QDate &from, const QDate &to) override;

    /**
     * @brief Analyse une réponse JSON Yahoo Finance (/v8/finance/chart/) en liste de StockQuote.
     *        Exposée en méthode statique pour permettre des tests unitaires déterministes hors ligne.
     */
    static QList<StockQuote> parseYahooChartJson(const QByteArray &payload,
                                                 const QString &fallbackSymbol,
                                                 const QDate &from = QDate(),
                                                 const QDate &to = QDate());

private:
    void requestViaCurl(const QString &cleanSymbol, const QUrl &url, const QDate &from, const QDate &to);

    QNetworkAccessManager *m_network = nullptr;
};

#endif // CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H
