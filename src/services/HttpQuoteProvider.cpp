/**
 * @file HttpQuoteProvider.cpp
 * @brief Implémentation du fournisseur de cotations réelles Yahoo Finance (B7).
 * @author Groupe 08
 */

#include "services/HttpQuoteProvider.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QSslSocket>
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

    // API publique Yahoo Finance (3 derniers mois de séances journalières, sans clé API)
    const QUrl url(QStringLiteral(
                       "https://query1.finance.yahoo.com/v8/finance/chart/%1?range=3mo&interval=1d")
                       .arg(QString::fromUtf8(QUrl::toPercentEncoding(cleanSymbol))));

    // Sous Windows avec Qt 5.12 sans DLL OpenSSL 1.1.1, on délègue l'HTTPS au curl natif Schannel
    if (!QSslSocket::supportsSsl()) {
        requestViaCurl(cleanSymbol, url, from, to);
        return;
    }

    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "Mozilla/5.0 (Cashflood Qt Client)");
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

        const QList<StockQuote> quotes = parseYahooChartJson(reply->readAll(), cleanSymbol, from, to);
        if (quotes.isEmpty()) {
            emit failed(cleanSymbol,
                        QStringLiteral("Symbole introuvable ou réponse vide pour %1.").arg(cleanSymbol));
            return;
        }

        emit quotesReady(cleanSymbol, quotes);
    });
}

QList<StockQuote> HttpQuoteProvider::parseYahooChartJson(const QByteArray &payload,
                                                         const QString &fallbackSymbol,
                                                         const QDate &from,
                                                         const QDate &to)
{
    QList<StockQuote> quotes;

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return quotes;
    }

    const QJsonArray results = doc.object()
                                   .value(QStringLiteral("chart"))
                                   .toObject()
                                   .value(QStringLiteral("result"))
                                   .toArray();
    if (results.isEmpty() || !results.first().isObject()) {
        return quotes;
    }

    const QJsonObject first = results.first().toObject();
    const QString resolvedSymbol = first.value(QStringLiteral("meta"))
                                       .toObject()
                                       .value(QStringLiteral("symbol"))
                                       .toString(fallbackSymbol)
                                       .toUpper();

    const QJsonArray timestamps = first.value(QStringLiteral("timestamp")).toArray();
    const QJsonArray quoteArr = first.value(QStringLiteral("indicators"))
                                    .toObject()
                                    .value(QStringLiteral("quote"))
                                    .toArray();
    if (quoteArr.isEmpty() || !quoteArr.first().isObject()) {
        return quotes;
    }

    const QJsonArray closes = quoteArr.first().toObject().value(QStringLiteral("close")).toArray();
    const int count = qMin(timestamps.size(), closes.size());

    for (int i = 0; i < count; ++i) {
        if (closes.at(i).isNull() || !closes.at(i).isDouble()) {
            continue;
        }
        const qint64 epochSecs = static_cast<qint64>(timestamps.at(i).toDouble());
        const QDate date = QDateTime::fromSecsSinceEpoch(epochSecs, Qt::UTC).date();
        if (!date.isValid()) {
            continue;
        }
        if (from.isValid() && date < from) {
            continue;
        }
        if (to.isValid() && date > to) {
            continue;
        }

        StockQuote q;
        q.symbol = resolvedSymbol;
        q.date = date;
        q.close = closes.at(i).toDouble();
        quotes.append(q);
    }

    return quotes;
}

void HttpQuoteProvider::requestViaCurl(const QString &cleanSymbol,
                                       const QUrl &url,
                                       const QDate &from,
                                       const QDate &to)
{
    auto *proc = new QProcess(this);
    connect(proc,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this,
            [this, proc, cleanSymbol, from, to](int exitCode, QProcess::ExitStatus exitStatus) {
                const QByteArray output = proc->readAllStandardOutput();
                const QString errText = QString::fromUtf8(proc->readAllStandardError()).trimmed();
                proc->deleteLater();

                if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                    emit failed(cleanSymbol,
                                QStringLiteral("Réseau indisponible pour %1 (%2).")
                                    .arg(cleanSymbol,
                                         errText.isEmpty() ? QStringLiteral("échec HTTPS") : errText));
                    return;
                }

                const QList<StockQuote> quotes = parseYahooChartJson(output, cleanSymbol, from, to);
                if (quotes.isEmpty()) {
                    emit failed(cleanSymbol,
                                QStringLiteral("Symbole introuvable ou réponse vide pour %1.").arg(cleanSymbol));
                    return;
                }

                emit quotesReady(cleanSymbol, quotes);
            });

    connect(proc, &QProcess::errorOccurred, this, [this, proc, cleanSymbol](QProcess::ProcessError) {
        proc->deleteLater();
        emit failed(cleanSymbol, QStringLiteral("Client HTTPS indisponible pour %1.").arg(cleanSymbol));
    });

    proc->start(QStringLiteral("curl"),
                QStringList{QStringLiteral("-sS"),
                            QStringLiteral("-L"),
                            QStringLiteral("-A"),
                            QStringLiteral("Mozilla/5.0 (Cashflood Qt Client)"),
                            QStringLiteral("--max-time"),
                            QStringLiteral("10"),
                            url.toString()});
}
