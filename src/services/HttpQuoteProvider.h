/**
 * @file HttpQuoteProvider.h
 * @brief Fournisseur HTTP asynchrone de cotations boursières publiques (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H
#define CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H

#include "services/IQuoteProvider.h"

class QNetworkAccessManager;

/**
 * @brief Interroge un flux CSV public en asynchrone sans jamais bloquer l'interface.
 */
class HttpQuoteProvider : public IQuoteProvider
{
    Q_OBJECT

public:
    explicit HttpQuoteProvider(QObject *parent = nullptr);

    void request(const QString &symbol, const QDate &from, const QDate &to) override;

private:
    QNetworkAccessManager *m_network = nullptr;
};

#endif // CASHFLOOD_SERVICES_HTTPQUOTEPROVIDER_H
