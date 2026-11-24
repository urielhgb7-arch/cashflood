/**
 * @file FileQuoteProvider.cpp
 * @brief Implémentation du fournisseur local de cotations boursières (B7).
 * @author Groupe 08
 */

#include "services/FileQuoteProvider.h"

#include "utils/AppInfo.h"

#include <QFile>
#include <QTextStream>
#include <QTime>

FileQuoteProvider::FileQuoteProvider(QObject *parent)
    : IQuoteProvider(parent)
{
}

void FileQuoteProvider::request(const QString &symbol,
                                StockTimeframe timeframe,
                                const QDate &from,
                                const QDate &to)
{
    AppInfo::ensureResourcesLoaded();

    const QString cleanSymbol = symbol.trimmed().toUpper();
    if (cleanSymbol.isEmpty()) {
        emit failed(cleanSymbol, timeframe, QStringLiteral("Symbole boursier vide."));
        return;
    }

    const QString resourcePath = QStringLiteral(":/stocks/%1.csv").arg(cleanSymbol);
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit failed(cleanSymbol,
                    timeframe,
                    QStringLiteral("Aucune cotation locale disponible pour %1.").arg(cleanSymbol));
        return;
    }

    QList<StockQuote> quotes;
    QTextStream in(&file);
    in.setCodec("UTF-8");

    bool firstLine = true;
    double prevClose = 0.0;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) {
            continue;
        }
        if (firstLine) {
            firstLine = false;
            if (line.toLower().startsWith(QStringLiteral("date"))) {
                continue;
            }
        }

        const QStringList parts = line.split(QLatin1Char(','));
        if (parts.size() < 2) {
            continue;
        }

        const QDate date = QDate::fromString(parts.at(0).trimmed(), Qt::ISODate);
        bool priceOk = false;
        const double close = parts.at(1).trimmed().toDouble(&priceOk);
        if (!date.isValid() || !priceOk) {
            continue;
        }
        if (from.isValid() && date < from) {
            continue;
        }
        if (to.isValid() && date > to) {
            continue;
        }

        const double open = (prevClose > 0.0) ? prevClose : close;
        const double span = qAbs(close - open) * 0.35 + close * 0.004;

        StockQuote q;
        q.symbol = cleanSymbol;
        q.currency = cleanSymbol.endsWith(QStringLiteral(".BRVM"))
                         ? QStringLiteral("XOF")
                         : QStringLiteral("USD");
        q.date = date;
        q.timestamp = QDateTime(date, QTime(16, 0));
        q.open = open;
        q.high = qMax(open, close) + span;
        q.low = qMin(open, close) - span;
        q.close = close;
        prevClose = close;
        quotes.append(q);
    }

    if (quotes.isEmpty()) {
        emit failed(cleanSymbol,
                    timeframe,
                    QStringLiteral("Aucune donnée trouvée sur la période pour %1.").arg(cleanSymbol));
        return;
    }

    emit quotesReady(cleanSymbol, timeframe, quotes);
}
