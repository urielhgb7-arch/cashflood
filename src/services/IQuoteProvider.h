/**
 * @file IQuoteProvider.h
 * @brief Interface abstraite de fournisseur de cotations boursières (B7).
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

    virtual void request(const QString &symbol, const QDate &from, const QDate &to) = 0;

signals:
    void quotesReady(const QString &symbol, const QList<StockQuote> &quotes);
    void failed(const QString &symbol, const QString &message);
};

#endif // CASHFLOOD_SERVICES_IQUOTEPROVIDER_H
