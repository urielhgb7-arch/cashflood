/**
 * @file FileQuoteProvider.h
 * @brief Fournisseur local de cotations boursières depuis les ressources CSV embarquées (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_FILEQUOTEPROVIDER_H
#define CASHFLOOD_SERVICES_FILEQUOTEPROVIDER_H

#include "services/IQuoteProvider.h"

/**
 * @brief Lit des cotations d'exemple dans :/stocks/<SYMBOL>.csv pour un fonctionnement hors ligne fiable.
 */
class FileQuoteProvider : public IQuoteProvider
{
    Q_OBJECT

public:
    explicit FileQuoteProvider(QObject *parent = nullptr);

    void request(const QString &symbol,
                 StockTimeframe timeframe = StockTimeframe::Days30,
                 const QDate &from = QDate(),
                 const QDate &to = QDate()) override;
};

#endif // CASHFLOOD_SERVICES_FILEQUOTEPROVIDER_H
