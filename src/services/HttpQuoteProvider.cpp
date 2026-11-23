/**
 * @file HttpQuoteProvider.cpp
 * @brief Implémentation du fournisseur HTTP asynchrone de cotations boursières (B7).
 * @author Groupe 08
 */

#include "services/HttpQuoteProvider.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

HttpQuoteProvider::HttpQuoteProvider(QObject *parent)
    : IQuoteProvider(parent)
    , m_network(new QNetworkAccessManager(this))
{
}

void HttpQuoteProvider::request(const QString &symbol, const QDate &from, const QDate &to)
{
    const QString cleanSymbol = symbol.trimmed().toUpper();
    if (cleanSymbol.isEmpty()) {
        emit failed(cleanSymbol, QStringLiteral("Symbole boursier vide."));
        return;
    }

    // Flux CSV journalier public (format Stooq : Date,Open,High,Low,Close,Volume)
    const QUrl url(QStringLiteral("https://stooq.com/q/d/l/?s=%1.us&i=d").arg(cleanSymbol.toLower()));
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);

    QNetworkReply *reply = m_network->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, cleanSymbol, from, to]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit failed(cleanSymbol,
                        QStringLiteral("Réseau indisponible pour %1 (%2).")
                            .arg(cleanSymbol, reply->errorString()));
            return;
        }

        const QString body = QString::fromUtf8(reply->readAll());
        const QStringList lines = body.split(QLatin1Char('\n'), QString::SkipEmptyParts);
        QList<StockQuote> quotes;

        for (int i = 1; i < lines.size(); ++i) {
            const QStringList cols = lines.at(i).trimmed().split(QLatin1Char(','));
            if (cols.size() < 5) {
                continue;
            }
            const QDate date = QDate::fromString(cols.at(0).trimmed(), Qt::ISODate);
            bool ok = false;
            const double close = cols.at(4).trimmed().toDouble(&ok);
            if (!date.isValid() || !ok) {
                continue;
            }
            if (from.isValid() && date < from) {
                continue;
            }
            if (to.isValid() && date > to) {
                continue;
            }

            StockQuote quote;
            quote.symbol = cleanSymbol;
            quote.date = date;
            quote.close = close;
            quotes.append(quote);
        }

        if (quotes.isEmpty()) {
            emit failed(cleanSymbol,
                        QStringLiteral("Réponse distante vide ou non reconnue pour %1.").arg(cleanSymbol));
            return;
        }

        emit quotesReady(cleanSymbol, quotes);
    });
}
