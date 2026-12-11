/**
 * @file HttpQuoteProvider.cpp
 * @brief Implémentation du fournisseur de cotations réelles Yahoo Finance et BRVM (B7).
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
#include <QRegularExpression>
#include <QSslSocket>
#include <QTime>
#include <QTimer>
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
    case StockTimeframe::Week1:
        cutoff = latest.addDays(-7);
        break;
    case StockTimeframe::Days14:
        cutoff = latest.addDays(-14);
        break;
    case StockTimeframe::Days30:
        cutoff = latest.addDays(-30);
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

double parseFrenchNumber(QString raw)
{
    raw.remove(QChar(0x00A0));
    raw.remove(QLatin1Char(' '));
    raw.replace(QLatin1Char(','), QLatin1Char('.'));
    bool ok = false;
    const double v = raw.trimmed().toDouble(&ok);
    return ok ? v : 0.0;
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

    const QPair<QString, int> flightKey(cleanSymbol, static_cast<int>(timeframe));
    if (m_inFlight.contains(flightKey)) {
        return;
    }
    m_inFlight.insert(flightKey);

    const bool isBrvm = cleanSymbol.endsWith(QStringLiteral(".BRVM"));
    QUrl url;
    if (isBrvm) {
        const QString brvmTicker = cleanSymbol.left(cleanSymbol.size() - 5);
        url = QUrl(QStringLiteral("https://www.richbourse.com/common/mouvements/index/%1")
                       .arg(QString::fromUtf8(QUrl::toPercentEncoding(brvmTicker))));
    } else {
        QString range;
        QString interval;
        yahooQueryParams(timeframe, range, interval);
        url = QUrl(QStringLiteral(
                       "https://query1.finance.yahoo.com/v8/finance/chart/%1?range=%2&interval=%3")
                       .arg(QString::fromUtf8(QUrl::toPercentEncoding(cleanSymbol)), range, interval));
    }

    // Sous Windows avec Qt 5.12 sans DLL OpenSSL 1.1.1, on délègue l'HTTPS au curl natif Schannel
    if (!QSslSocket::supportsSsl()) {
        requestViaCurl(cleanSymbol, timeframe, url, isBrvm, from, to);
        return;
    }

    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "Mozilla/5.0 (Cashflood Qt Client)");
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);

    QNetworkReply *reply = m_network->get(req);
    QTimer::singleShot(4500, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::finished, this, [this, reply, cleanSymbol, timeframe, flightKey, isBrvm, from, to]() {
        m_inFlight.remove(flightKey);
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit failed(cleanSymbol,
                        timeframe,
                        QStringLiteral("Réseau indisponible pour %1 (%2).")
                            .arg(cleanSymbol, reply->errorString()));
            return;
        }

        const QByteArray payload = reply->readAll();
        const QList<StockQuote> quotes =
            isBrvm ? parseRichBourseHtml(payload, cleanSymbol, timeframe)
                   : parseYahooChartJson(payload, cleanSymbol, timeframe, from, to);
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
    const QJsonObject meta = first.value(QStringLiteral("meta")).toObject();
    const QString resolvedSymbol = meta.value(QStringLiteral("symbol"))
                                       .toString(fallbackSymbol)
                                       .toUpper();
    const QString nativeCurrency = meta.value(QStringLiteral("currency"))
                                       .toString(QStringLiteral("USD"))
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
        q.currency = nativeCurrency;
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

QList<StockQuote> HttpQuoteProvider::parseRichBourseHtml(const QByteArray &payload,
                                                         const QString &symbol,
                                                         StockTimeframe timeframe)
{
    QList<StockQuote> quotes;
    const QString html = QString::fromUtf8(payload);
    if (html.isEmpty()) {
        return quotes;
    }

    // Extraction de la série journalière Highcharts embarquée : [[timestampMs, close], ...]
    const QRegularExpression seriesRe(QStringLiteral(R"(\[\[(\d{12,13},[^\]]+\](?:,\[\d{12,13},[^\]]+\])+)\])"));
    const QRegularExpressionMatch seriesMatch = seriesRe.match(html);
    if (!seriesMatch.hasMatch()) {
        return quotes;
    }

    const QString seriesBody = seriesMatch.captured(1);
    const QRegularExpression pairRe(QStringLiteral(R"((\d{12,13})\s*,\s*([0-9]+(?:\.[0-9]+)?))"));
    QRegularExpressionMatchIterator it = pairRe.globalMatch(seriesBody);

    double prevClose = 0.0;
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const qint64 ms = m.captured(1).toLongLong();
        const double close = m.captured(2).toDouble();
        const QDateTime dt = QDateTime::fromMSecsSinceEpoch(ms, Qt::UTC);
        if (!dt.isValid() || close <= 0.0) {
            continue;
        }

        const double open = (prevClose > 0.0) ? prevClose : close;
        StockQuote q;
        q.symbol = symbol.toUpper();
        q.currency = QStringLiteral("XOF");
        q.date = dt.date();
        q.timestamp = QDateTime(q.date, QTime(16, 0));
        q.open = open;
        q.high = qMax(open, close);
        q.low = qMin(open, close);
        q.close = close;
        prevClose = close;
        quotes.append(q);
    }

    // Enrichit la dernière séance avec le vrai OHLC du tableau HTML (Ouverture / Plus haut / Plus bas)
    if (!quotes.isEmpty()) {
        auto extractField = [&html](const QString &label) -> double {
            const QRegularExpression re(
                QStringLiteral("%1[^<]*</td>\\s*<td[^>]*>([^<]+)<").arg(label),
                QRegularExpression::CaseInsensitiveOption);
            const QRegularExpressionMatch match = re.match(html);
            return match.hasMatch() ? parseFrenchNumber(match.captured(1)) : 0.0;
        };

        const double o = extractField(QStringLiteral("Ouverture \\(FCFA\\)"));
        const double h = extractField(QStringLiteral("Plus haut \\(FCFA\\)"));
        const double l = extractField(QStringLiteral("Plus bas \\(FCFA\\)"));
        const double c = extractField(QStringLiteral("Clôture jour \\(FCFA\\)"));

        StockQuote &last = quotes.last();
        if (o > 0.0) {
            last.open = o;
        }
        if (h > 0.0) {
            last.high = h;
        }
        if (l > 0.0) {
            last.low = l;
        }
        if (c > 0.0) {
            last.close = c;
        }
    }

    // Découpage selon l'horizon choisi (la BRVM publie en séances journalières)
    if (timeframe == StockTimeframe::Hour1 || timeframe == StockTimeframe::Hours24) {
        if (quotes.size() > 5) {
            return quotes.mid(quotes.size() - 5);
        }
        return quotes;
    }

    return sliceRecentTimeframe(quotes, timeframe);
}

void HttpQuoteProvider::requestViaCurl(const QString &cleanSymbol,
                                       StockTimeframe timeframe,
                                       const QUrl &url,
                                       bool isBrvm,
                                       const QDate &from,
                                       const QDate &to)
{
    auto *proc = new QProcess(this);
    const QPair<QString, int> flightKey(cleanSymbol, static_cast<int>(timeframe));
    connect(proc,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this,
            [this, proc, cleanSymbol, timeframe, flightKey, isBrvm, from, to](int exitCode, QProcess::ExitStatus exitStatus) {
                m_inFlight.remove(flightKey);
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
                    isBrvm ? parseRichBourseHtml(output, cleanSymbol, timeframe)
                           : parseYahooChartJson(output, cleanSymbol, timeframe, from, to);
                if (quotes.isEmpty()) {
                    emit failed(cleanSymbol,
                                timeframe,
                                QStringLiteral("Symbole introuvable ou réponse vide pour %1.").arg(cleanSymbol));
                    return;
                }

                emit quotesReady(cleanSymbol, timeframe, quotes);
            });

    connect(proc, &QProcess::errorOccurred, this, [this, proc, cleanSymbol, timeframe, flightKey](QProcess::ProcessError) {
        m_inFlight.remove(flightKey);
        proc->deleteLater();
        emit failed(cleanSymbol, timeframe, QStringLiteral("Client HTTPS indisponible pour %1.").arg(cleanSymbol));
    });

    proc->start(QStringLiteral("curl"),
                QStringList{QStringLiteral("-sS"),
                            QStringLiteral("-L"),
                            QStringLiteral("-A"),
                            QStringLiteral("Mozilla/5.0 (Cashflood Qt Client)"),
                            QStringLiteral("--connect-timeout"),
                            QStringLiteral("3"),
                            QStringLiteral("--max-time"),
                            QStringLiteral("4"),
                            url.toString()});
}
