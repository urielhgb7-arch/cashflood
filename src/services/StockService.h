/**
 * @file StockService.h
 * @brief Service de suivi des valeurs boursières avec repli automatique hors ligne (B7).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_STOCKSERVICE_H
#define CASHFLOOD_SERVICES_STOCKSERVICE_H

#include "models/StockQuote.h"

#include <QList>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>

class FileQuoteProvider;
class IQuoteProvider;
class SettingsService;

/**
 * @brief Gère la liste de valeurs suivies, le cache mémoire des cotations et le repli local.
 */
class StockService : public QObject
{
    Q_OBJECT

public:
    StockService(IQuoteProvider *provider,
                 SettingsService *settingsService = nullptr,
                 QObject *parent = nullptr);

    void refresh(const QString &symbol);
    void reloadWatchedSymbols();
    QList<StockQuote> quotes(const QString &symbol) const;
    QStringList watchedSymbols() const;
    bool addSymbol(const QString &symbol);
    bool removeSymbol(const QString &symbol);

signals:
    void quotesUpdated(const QString &symbol);
    void refreshFailed(const QString &symbol, const QString &message);

private:
    void saveWatchedSymbols(const QStringList &symbols);

    IQuoteProvider *m_provider = nullptr;
    FileQuoteProvider *m_fallbackProvider = nullptr;
    SettingsService *m_settingsService = nullptr;
    QStringList m_watchedSymbols;
    QMap<QString, QList<StockQuote>> m_cache;
};

#endif // CASHFLOOD_SERVICES_STOCKSERVICE_H
