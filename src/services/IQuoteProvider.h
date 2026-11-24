/**
 * @file IQuoteProvider.h
 * @brief Interface abstraite de fournisseur de cotations boursières OHLC (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_IQUOTEPROVIDER_H
#define CASHFLOOD_SERVICES_IQUOTEPROVIDER_H

#include "models/StockQuote.h"

#include <QDate>
#include <QList>
#include <QObject>
#include <QString>

/**
 * @brief Contrat asynchrone implémenté par FileQuoteProvider (hors ligne) et HttpQuoteProvider (en ligne).
 */
class IQuoteProvider : public QObject
{
    Q_OBJECT

public:
    explicit IQuoteProvider(QObject *parent = nullptr)
        : QObject(parent)
    {
    }
    ~IQuoteProvider() override = default;

    /**
     * @brief Demande les cotations pour un symbole et un horizon temporel donnés.
     */
    virtual void request(const QString &symbol,
                         StockTimeframe timeframe,
                         const QDate &from = QDate(),
                         const QDate &to = QDate()) = 0;

signals:
    void quotesReady(const QString &symbol,
                     StockTimeframe timeframe,
                     const QList<StockQuote> &quotes);
    void failed(const QString &symbol,
                StockTimeframe timeframe,
                const QString &message);
};

#endif // CASHFLOOD_SERVICES_IQUOTEPROVIDER_H
