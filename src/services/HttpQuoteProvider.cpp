/**
 * @file HttpQuoteProvider.cpp
 * @brief Implémentation du fournisseur de cotations réelles Yahoo Finance OHLC (B7).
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

namespace {

void yahooQueryParams(StockTimeframe timeframe, QString &outRange, QString &outInterval)
{
    switch (timeframe) {
    case StockTimeframe::Hour1:
        outRange = QStringLiteral("1d");
        outInterval = QStringLiteral("1m");
        return;
    case StockTimeframe::Hours24:
        outRange = QStringLiteral("2d");
        outInterval = QStringLiteral("5m");
        return;
    case StockTimeframe::Week1:
        outRange = QStringLiteral("5d");
        outInterval = QStringLiteral("15m");
        return;
    case StockTimeframe::Days14:
        outRange = QStringLiteral("1mo");
        outInterval = QStringLiteral("1h");
        return;
    case StockTimeframe::Days30:
        outRange = QStringLiteral("1mo");
        outInterval = QStringLiteral("1d");
        return;
    case StockTimeframe::Year1:
        outRange = QStringLiteral("1y");
        outInterval = QStringLiteral("1d");
        return;
    case StockTimeframe::Years5:
        outRange = QStringLiteral("5y");
        outInterval = QStringLiteral("1wk");
        return;
    case StockTimeframe::Max:
        outRange = QStringLiteral("max");
        outInterval = QStringLiteral("1mo");
        return;
    }
    outRange = QStringLiteral("1mo");
    outInterval = QStringLiteral("1d");
}

QList<StockQuote> sliceRecentTimeframe(const QList<StockQuote> &all, StockTimeframe timeframe)
{
    if (all.isEmpty()) {
        return all;
    }

    const QDateTime latest = all.last().timestamp;
    QDateTime cutoff;
    switch (timeframe) {
    case StockTimeframe::Hour1:
        cutoff = latest.addSecs(-3600);
        break;
    case StockTimeframe::Hours24:
        cutoff = latest.addSecs(-86400);
        break;
    case StockTimeframe::Days14:
        cutoff = latest.addDays(-14);
        break;
    default:
        return all;
    }

    QList<StockQuote> filtered;
    for (const StockQuote &q : all) {
        if (q.timestamp >= cutoff) {
            filtered.append(q);
        }
    }
    return filtered.isEmpty() ? all : filtered;
}

} // namespace

HttpQuoteProvider::HttpQuoteProvider(QObject *parent)
    : IQuoteProvider(parent)
    , m_network(new QNetworkAccessManager(this))
{
}

void HttpQuoteProvider::request(const QString &symbol,
                                StockTimeframe timeframe,
                                const QDate &from,
                                const QDate &to)
{
    const QString cleanSymbol = symbol.trimmed().toUpper();
    if (cleanSymbol.isEmpty()) {
        emit failed(cleanSymbol, timeframe, QStringLiteral("Symbole boursier vide."));
        return;
    }

    QString range;
    QString interval;
    yahooQueryParams(timeframe, range, interval);

    const QUrl url(QStringLiteral(
                       "https://query1.finance.yahoo.com/v8/finance/chart/%1?range=%2&interval=%3")
                       .arg(QString::fromUtf8(QUrl::toPercentEncoding(cleanSymbol)), range, interval));

    // Sous Windows avec Qt 5.12 sans DLL OpenSSL 1.1.1, on délègue l'HTTPS au curl natif Schannel
    if (!QSslSocket::supportsSsl()) {
        requestViaCurl(cleanSymbol, timeframe, url, from, to);
        return;
    }

    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "Mozilla/5.0 (Cashflood Qt Client)");
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);

    QNetworkReply *reply = m_network->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, cleanSymbol, timeframe, from, to]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit failed(cleanSymbol,
                        timeframe,
                        QStringLiteral("Réseau indisponible pour %1 (%2).")
                            .arg(cleanSymbol, reply->errorString()));
            return;
        }

        const QList<StockQuote> quotes =
            parseYahooChartJson(reply->readAll(), cleanSymbol, timeframe, from, to);
        if (quotes.isEmpty()) {
            emit failed(cleanSymbol,
                        timeframe,
                        QStringLiteral("Symbole introuvable ou réponse vide pour %1.").arg(cleanSymbol));
            return;
        }

        emit quotesReady(cleanSymbol, timeframe, quotes);
    });
}

QList<StockQuote> HttpQuoteProvider::parseYahooChartJson(const QByteArray &payload,
                                                         const QString &fallbackSymbol,
                                                         StockTimeframe timeframe,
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

    const QJsonObject ohlcObj = quoteArr.first().toObject();
    const QJsonArray opens = ohlcObj.value(QStringLiteral("open")).toArray();
    const QJsonArray highs = ohlcObj.value(QStringLiteral("high")).toArray();
    const QJsonArray lows = ohlcObj.value(QStringLiteral("low")).toArray();
    const QJsonArray closes = ohlcObj.value(QStringLiteral("close")).toArray();
    const int count = qMin(timestamps.size(), closes.size());

    for (int i = 0; i < count; ++i) {
        if (closes.at(i).isNull() || !closes.at(i).isDouble()) {
            continue;
        }
        const qint64 epochSecs = static_cast<qint64>(timestamps.at(i).toDouble());
        const QDateTime dt = QDateTime::fromSecsSinceEpoch(epochSecs, Qt::LocalTime);
        const QDate date = dt.date();
        if (!date.isValid()) {
            continue;
        }
        if (from.isValid() && date < from) {
            continue;
        }
        if (to.isValid() && date > to) {
            continue;
        }

        const double closeVal = closes.at(i).toDouble();
        const double openVal = (i < opens.size() && opens.at(i).isDouble())
                                   ? opens.at(i).toDouble()
                                   : closeVal;
        const double highVal = (i < highs.size() && highs.at(i).isDouble())
                                   ? highs.at(i).toDouble()
                                   : qMax(openVal, closeVal);
        const double lowVal = (i < lows.size() && lows.at(i).isDouble())
                                  ? lows.at(i).toDouble()
                                  : qMin(openVal, closeVal);

        StockQuote q;
        q.symbol = resolvedSymbol;
        q.date = date;
        q.timestamp = dt;
        q.open = openVal;
        q.high = highVal;
        q.low = lowVal;
        q.close = closeVal;
        quotes.append(q);
    }

    return sliceRecentTimeframe(quotes, timeframe);
}

void HttpQuoteProvider::requestViaCurl(const QString &cleanSymbol,
                                       StockTimeframe timeframe,
                                       const QUrl &url,
                                       const QDate &from,
                                       const QDate &to)
{
    auto *proc = new QProcess(this);
    connect(proc,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this,
            [this, proc, cleanSymbol, timeframe, from, to](int exitCode, QProcess::ExitStatus exitStatus) {
                const QByteArray output = proc->readAllStandardOutput();
                const QString errText = QString::fromUtf8(proc->readAllStandardError()).trimmed();
                proc->deleteLater();

                if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                    emit failed(cleanSymbol,
                                timeframe,
                                QStringLiteral("Réseau indisponible pour %1 (%2).")
                                    .arg(cleanSymbol,
                                         errText.isEmpty() ? QStringLiteral("échec HTTPS") : errText));
                    return;
                }

                const QList<StockQuote> quotes =
                    parseYahooChartJson(output, cleanSymbol, timeframe, from, to);
                if (quotes.isEmpty()) {
                    emit failed(cleanSymbol,
                                timeframe,
                                QStringLiteral("Symbole introuvable ou réponse vide pour %1.").arg(cleanSymbol));
                    return;
                }

                emit quotesReady(cleanSymbol, timeframe, quotes);
            });

    connect(proc, &QProcess::errorOccurred, this, [this, proc, cleanSymbol, timeframe](QProcess::ProcessError) {
        proc->deleteLater();
        emit failed(cleanSymbol, timeframe, QStringLiteral("Client HTTPS indisponible pour %1.").arg(cleanSymbol));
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
