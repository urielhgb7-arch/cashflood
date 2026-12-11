# Diagramme de Classes : Ca$hfl00d

Architecture en couches strictement isolée : **Vues (`src/views/`) -> Modèles Qt (`src/qtmodels/`) -> Services (`src/services/`) -> Dépôts (`src/db/`) -> SQLite**.
Aucune vue ne contient de requête SQL et la couche métier reste indépendante des widgets.
Voir également [`DIAGRAMMES_UML.md`](DIAGRAMMES_UML.md) et [`ARCHITECTURE.md`](ARCHITECTURE.md).

## 1. Version simplifiée (Vue macro des couches)

```mermaid
classDiagram
    class MainWindow {
        +navigateToPage(index) void
        +openCommandPalette() void
        +openDangerZone() void
    }

    class AppContext {
        +initialize(dbPath) bool
        +resetAllData() bool
        +loadDemoData() bool
    }

    class AccountService
    class TransactionService
    class BudgetService
    class DebtService
    class ReportService
    class StockService
    class DatabaseManager
    class Account
    class Transaction
    class Budget
    class Debt

    MainWindow --> AppContext : pilote
    AppContext *-- DatabaseManager
    AppContext *-- AccountService
    AppContext *-- TransactionService
    AppContext *-- BudgetService
    AppContext *-- DebtService
    AppContext *-- ReportService
    AppContext *-- StockService

    Account "1" -- "0..*" Transaction : contient
    Budget "0..*" -- "1..*" Transaction : surveille
    DebtService ..> Debt : gere
    DebtService ..> TransactionService : impute
```

## 2. Version détaillée (Diagramme UML complet)

```mermaid
classDiagram
    class AppContext {
        -DatabaseManager m_database
        -AccountService m_accountService
        -TransactionService m_transactionService
        -CategoryService m_categoryService
        -BudgetService m_budgetService
        -DebtService m_debtService
        -StatisticsService m_statisticsService
        -ReportService m_reportService
        -ImportExportService m_importExportService
        -StockService m_stockService
        +initialize(dbPath) bool
        +loadDemoData() bool
        +resetAllData() bool
    }

    class DatabaseManager {
        -QSqlDatabase m_db
        +open(path) bool
        +createSchema() bool
        +resetAll() bool
    }

    class Account {
        +int id
        +QString name
        +AccountType type
        +qint64 initialBalance
        +QString currency
        +QString color
        +int position
    }

    class Transaction {
        +int id
        +int accountId
        +int categoryId
        +TransactionKind kind
        +qint64 amount
        +QDate date
        +QString description
        +int recurringId
        +QList~int~ tagIds
    }

    class Budget {
        +int id
        +QString name
        +qint64 limitAmount
        +BudgetPeriod period
        +QDate startDate
        +bool active
        +QList~int~ categoryIds
    }

    class DebtInitialImpact {
        <<enumeration>>
        None
        CreditAccount
        ExpenseAccount
    }

    class Debt {
        +int id
        +QString title
        +QString counterparty
        +DebtKind kind
        +qint64 totalAmount
        +qint64 paidAmount
        +QDate dueDate
        +remainingAmount() qint64
        +isSettled() bool
    }

    class AccountService {
        +create(acc) bool
        +update(acc) bool
        +remove(id, deleteTx) bool
        +rawBalanceOf(id) qint64
        +balanceOf(id) qint64
        +deficitOf(id) qint64
        +totalBalance() qint64
        +rawTotalBalance() qint64
        +canAfford(accId, amount, ignoreTxId) bool
    }

    class TransactionService {
        +add(tx) bool
        +update(tx) bool
        +remove(id) bool
        +search(filter) QList~Transaction~
        -validate(tx) bool
    }

    class DebtService {
        +add(debt) bool
        +addWithInitialMovement(debt, impact, accountId, categoryId) bool
        +recordPayment(debtId, paymentAmount, accountId, categoryId, date) bool
        +summary(today) DebtSummary
        +dueSoonOrOverdue(today, withinDays) QList~Debt~
    }

    class StatisticsService {
        +expensesByCategory(from, to, accountId) QList~CategoryTotal~
        +incomeByCategory(from, to, accountId) QList~CategoryTotal~
        +periodSummary(from, to, accountId) MonthlySummary
        +monthlySummary(month) MonthlySummary
        +dailyCashFlow(from, to) QMap~QDate, DailyCashFlow~
        +safeToSpendDaily(balance, costs, refDate) qint64
        +financialHealthScore(refDate, assets, debt, alerts) int
    }

    class ReportService {
        +exportMonthlyPdf(month, path) bool
        +exportPeriodPdf(from, to, path, accountId, label) bool
    }

    class StockService {
        +refresh(symbol, timeframe) void
        +convertedQuotes(symbol, timeframe) QList~StockQuote~
        +displayCurrency() QString
        +addWatchedSymbol(symbol) void
    }

    class MainWindow {
        -AppContext m_context
        -MacDockWidget m_dock
        -MediaPlayerWidget m_mediaPlayer
        -FloatingThemeButton m_floatingThemeBtn
        -SimulatorWindow m_simulatorWindow
        +navigateToPage(index) void
        +openExportCenter() void
        +openCommandPalette() void
        +openSimulator() void
    }

    class DocumentExportDialog {
        -RichDateEdit m_fromEdit
        -RichDateEdit m_toEdit
        -QComboBox m_accountCombo
        +onGeneratePdf() void
        +onGenerateCsv() void
        +onGenerateJson() void
    }

    class DebtEditDialog {
        -QComboBox m_kindCombo
        -QComboBox m_impactCombo
        -QComboBox m_accountCombo
        -QComboBox m_categoryCombo
        +initialImpact() DebtInitialImpact
        +selectedAccountId() int
        +selectedCategoryId() int
    }

    AppContext *-- DatabaseManager
    AppContext *-- AccountService
    AppContext *-- TransactionService
    AppContext *-- DebtService
    AppContext *-- StatisticsService
    AppContext *-- ReportService
    AppContext *-- StockService

    AccountService ..> Account : gere
    TransactionService ..> Transaction : valide
    TransactionService ..> BudgetService : notifie
    DebtService ..> Debt : gere
    DebtService ..> DebtInitialImpact : utilise
    DebtService ..> TransactionService : cree mouvement
    StatisticsService ..> TransactionRepository : agrege
    ReportService ..> StatisticsService : lit
    ReportService ..> BudgetService : lit

    MainWindow --> AppContext : utilise
    MainWindow *-- MacDockWidget
    MainWindow ..> DocumentExportDialog : ouvre
    DocumentExportDialog --> ReportService : exporte PDF
    DebtEditDialog --> DebtService : cree avec imputation
    Account "1" -- "0..*" Transaction : porte
    Budget "0..*" -- "1..*" Transaction : surveille par categorie
```
