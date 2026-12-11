/**
 * @file AppContext.h
 * @brief Racine de composition unique créant et possédant base, repositories et services.
 * @author Groupe 08
 */

#ifndef CASHFLOOD_SERVICES_APPCONTEXT_H
#define CASHFLOOD_SERVICES_APPCONTEXT_H

#include "db/AccountRepository.h"
#include "db/BudgetRepository.h"
#include "db/CategoryRepository.h"
#include "db/DatabaseManager.h"
#include "db/DebtRepository.h"
#include "db/RecurringTransactionRepository.h"
#include "db/SettingsRepository.h"
#include "db/TagRepository.h"
#include "db/TransactionRepository.h"
#include "db/TransferRepository.h"

#include <QObject>
#include <QString>
#include <memory>

class AccountService;
class BudgetService;
class CategoryService;
class DebtService;
class ImportExportService;
class IQuoteProvider;
class RecurrenceService;
class ReportService;
class SettingsService;
class StatisticsService;
class StockService;
class TagService;
class TransactionService;
class TransferService;

/**
 * @brief Centralise l'initialisation, la durée de vie et le câblage de toutes les couches métier.
 *        Passé par référence à MainWindow : aucune vue n'instancie de repository ou de SQL.
 */
class AppContext : public QObject
{
    Q_OBJECT

public:
    explicit AppContext(QObject *parent = nullptr);
    ~AppContext() override;

    bool initialize(const QString &dbPath = DatabaseManager::defaultDatabasePath());
    bool resetAllData();
    bool loadDemoData();
    QString lastError() const;

    DatabaseManager &database();
    TransactionService &transactions();
    AccountService &accounts();
    CategoryService &categories();
    BudgetService &budgets();
    TagService &tags();
    RecurrenceService &recurrences();
    StatisticsService &statistics();
    ImportExportService &importExport();
    ReportService &reports();
    SettingsService &settings();
    StockService &stocks();
    DebtService &debts();
    TransferService &transfers();

    void pushNotification(const QString &title, const QString &message, bool isWarning = false);

signals:
    void dataReset();
    void notificationRequested(const QString &title, const QString &message, bool isWarning);

private:
    DatabaseManager m_database;
    AccountRepository m_accountRepo;
    CategoryRepository m_categoryRepo;
    TransactionRepository m_transactionRepo;
    BudgetRepository m_budgetRepo;
    TagRepository m_tagRepo;
    RecurringTransactionRepository m_recurringRepo;
    SettingsRepository m_settingsRepo;
    DebtRepository m_debtRepo;
    TransferRepository m_transferRepo;

    std::unique_ptr<AccountService> m_accountService;
    std::unique_ptr<CategoryService> m_categoryService;
    std::unique_ptr<BudgetService> m_budgetService;
    std::unique_ptr<TransactionService> m_transactionService;
    std::unique_ptr<TagService> m_tagService;
    std::unique_ptr<RecurrenceService> m_recurrenceService;
    std::unique_ptr<StatisticsService> m_statisticsService;
    std::unique_ptr<ImportExportService> m_importExportService;
    std::unique_ptr<ReportService> m_reportService;
    std::unique_ptr<SettingsService> m_settingsService;
    std::unique_ptr<IQuoteProvider> m_quoteProvider;
    std::unique_ptr<StockService> m_stockService;
    std::unique_ptr<DebtService> m_debtService;
    std::unique_ptr<TransferService> m_transferService;

    QString m_lastError;
};

#endif // CASHFLOOD_SERVICES_APPCONTEXT_H
