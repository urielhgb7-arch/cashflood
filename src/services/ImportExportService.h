/**
 * @file ImportExportService.h
 * @brief Import et export CSV (UTF-8, séparateur ';') et JSON avec rapport d'erreurs détaillé (B3).
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_IMPORTEXPORTSERVICE_H
#define CASHFLOOD_SERVICES_IMPORTEXPORTSERVICE_H

#include "models/ImportResult.h"
#include "models/TransactionFilter.h"

#include <QObject>
#include <QString>

class AccountRepository;
class CategoryRepository;
class TransactionRepository;
class TransactionService;

/**
 * @brief Assure la portabilité des données (CSV / JSON) avec validation ligne par ligne
 *        et écriture transactionnelle en lot via TransactionRepository::insertMany.
 */
class ImportExportService : public QObject
{
    Q_OBJECT

public:
    ImportExportService(TransactionRepository &transactionRepo,
                        AccountRepository &accountRepo,
                        CategoryRepository &categoryRepo,
                        TransactionService *transactionService = nullptr,
                        QObject *parent = nullptr);

    bool exportCsv(const QString &path,
                   const TransactionFilter &filter = TransactionFilter()) const;
    bool exportJson(const QString &path) const;

    ImportResult importCsv(const QString &path, int accountId);
    ImportResult importJson(const QString &path);

    QString lastError() const;

private:
    TransactionRepository &m_transactionRepo;
    AccountRepository &m_accountRepo;
    CategoryRepository &m_categoryRepo;
    TransactionService *m_transactionService = nullptr;
    mutable QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_IMPORTEXPORTSERVICE_H
