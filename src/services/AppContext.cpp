/**
 * @file AppContext.cpp
 * @brief Implémentation de la racine de composition AppContext.
 * @author Groupe 08
 */

#include "services/AppContext.h"

#include "services/AccountService.h"
#include "services/BudgetService.h"
#include "services/CategoryService.h"
#include "services/DebtService.h"
#include "services/HttpQuoteProvider.h"
#include "services/ImportExportService.h"
#include "services/RecurrenceService.h"
#include "services/ReportService.h"
#include "services/SettingsService.h"
#include "services/StatisticsService.h"
#include "services/StockService.h"
#include "services/TagService.h"
#include "services/TransactionService.h"
#include "services/TransferService.h"

AppContext::AppContext(QObject *parent)
    : QObject(parent)
    , m_accountRepo(m_database)
    , m_categoryRepo(m_database)
    , m_transactionRepo(m_database)
    , m_budgetRepo(m_database)
    , m_tagRepo(m_database)
    , m_recurringRepo(m_database)
    , m_settingsRepo(m_database)
    , m_debtRepo(m_database)
    , m_transferRepo(m_database)
    , m_accountService(new AccountService(m_accountRepo, m_transactionRepo))
    , m_categoryService(new CategoryService(m_categoryRepo))
    , m_budgetService(new BudgetService(m_budgetRepo, m_transactionRepo))
    , m_transactionService(new TransactionService(m_transactionRepo, m_accountRepo, m_categoryRepo, m_budgetService.get()))
    , m_tagService(new TagService(m_tagRepo))
    , m_recurrenceService(new RecurrenceService(m_recurringRepo, *m_transactionService))
    , m_statisticsService(new StatisticsService(m_transactionRepo))
    , m_importExportService(new ImportExportService(m_transactionRepo, m_accountRepo, m_categoryRepo, m_transactionService.get()))
    , m_reportService(new ReportService(*m_statisticsService, *m_budgetService))
    , m_settingsService(new SettingsService(m_settingsRepo))
    , m_quoteProvider(new HttpQuoteProvider())
    , m_stockService(new StockService(m_quoteProvider.get(), m_settingsService.get()))
    , m_debtService(new DebtService(m_debtRepo, m_transactionService.get()))
    , m_transferService(new TransferService(m_database, m_transferRepo, m_accountRepo, m_transactionRepo, *m_accountService, *m_transactionService))
{
    // Lorsque des transactions changent, les soldes de comptes et l'état des budgets changent aussi
    connect(m_transactionService.get(), &TransactionService::transactionsChanged,
            m_accountService.get(), &AccountService::accountsChanged);
    connect(m_transactionService.get(), &TransactionService::transactionsChanged,
            m_budgetService.get(), &BudgetService::budgetsChanged);
    connect(m_debtService.get(), &DebtService::debtSettled,
            this, [this](int, const QString &title, DebtKind kind) {
                const QString kindLabel = (kind == DebtKind::Payable)
                                              ? QStringLiteral("Dette soldée !")
                                              : QStringLiteral("Créance encaissée !");
                pushNotification(kindLabel,
                                 QStringLiteral("'%1' est maintenant réglée à 100 %.").arg(title));
            });
}

AppContext::~AppContext() = default;

bool AppContext::initialize(const QString &dbPath)
{
    m_lastError.clear();
    if (!m_database.open(dbPath)) {
        m_lastError = m_database.lastError();
        return false;
    }
    if (!m_database.createSchema()) {
        m_lastError = m_database.lastError();
        return false;
    }
    m_stockService->reloadWatchedSymbols();
    return true;
}

bool AppContext::resetAllData()
{
    m_lastError.clear();
    if (!m_database.resetAll()) {
        m_lastError = m_database.lastError();
        return false;
    }
    emit dataReset();
    return true;
}

bool AppContext::loadDemoData()
{
    m_lastError.clear();
    if (!m_database.loadDemoData()) {
        m_lastError = m_database.lastError();
        return false;
    }
    emit dataReset();
    return true;
}

QString AppContext::lastError() const
{
    return m_lastError;
}

DatabaseManager &AppContext::database() { return m_database; }
TransactionService &AppContext::transactions() { return *m_transactionService; }
AccountService &AppContext::accounts() { return *m_accountService; }
CategoryService &AppContext::categories() { return *m_categoryService; }
BudgetService &AppContext::budgets() { return *m_budgetService; }
TagService &AppContext::tags() { return *m_tagService; }
RecurrenceService &AppContext::recurrences() { return *m_recurrenceService; }
StatisticsService &AppContext::statistics() { return *m_statisticsService; }
ImportExportService &AppContext::importExport() { return *m_importExportService; }
ReportService &AppContext::reports() { return *m_reportService; }
SettingsService &AppContext::settings() { return *m_settingsService; }
StockService &AppContext::stocks() { return *m_stockService; }
DebtService &AppContext::debts() { return *m_debtService; }
TransferService &AppContext::transfers() { return *m_transferService; }

void AppContext::pushNotification(const QString &title, const QString &message, bool isWarning)
{
    emit notificationRequested(title, message, isWarning);
}
