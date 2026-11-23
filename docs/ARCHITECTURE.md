# Architecture et Contrat des Couches — Ca$hfl00d (Groupe 08)

Ce document fixe **le contrat des couches et des signatures** de l'application **Ca$hfl00d** pour que les 4 membres puissent travailler en parallèle sans conflit.
Toutes les signatures respectent les règles de [`CONTRIBUTING.md`](../CONTRIBUTING.md) : noms en anglais, commentaires Doxygen et intentions en français, montants en entiers (`qint64`).

---

## 1. Structure du dépôt

```
Cashflood/                      (racine du dépôt)
├── CMakeLists.txt              build : bibliothèque cashflood_core + exécutable Cashflood + tests
├── README.md · CONTRIBUTING.md · .gitignore
├── .github/
│   ├── workflows/ci.yml        CI : garde-fous, titre de PR, compilation et tests
│   └── pull_request_template.md
├── src/
│   ├── main.cpp                point d'entrée (fenêtre provisoire)
│   ├── models/                 énumérations et structures de données
│   ├── db/                     DatabaseManager + Repositories
│   ├── services/               logique métier
│   ├── qtmodels/               modèles de tableaux Qt
│   ├── views/                  fenêtres et écrans
│   └── utils/AppInfo.h/.cpp
├── resources/
│   ├── resources.qrc
│   └── sql/001_init.sql        schéma initial
├── tests/
│   ├── CMakeLists.txt          un test ctest par fichier tst_*.cpp
│   ├── tst_smoke.cpp
│   └── tst_models.cpp
└── docs/
    ├── ARCHITECTURE.md         contrat des couches et des signatures
    ├── JOURNAL.md              journal des décisions techniques
    └── suivi.html              page de suivi des tâches (cases a1..a14, t1..t11, g1..g11, j1..j14)
```

---

## 2. Flux entre les couches

```
views/  ──►  qtmodels/  ──►  services/  ──►  db/ (Repositories + DatabaseManager)  ──►  SQLite
  │             │               │                        │
  └─────────────┴───────────────┴────────────────────────┴──►  models/ & utils/
```

---

## 3. Règles d'architecture

1. **Aucune vue ne contient de SQL** : tout le SQL (`QtSql`) est isolé dans `src/db/`.
2. **Aucune logique métier dans `src/db/` ni dans `src/views/`** : les calculs de soldes, budgets et validations vivent dans `src/services/`.
3. **Les montants sont des entiers (`qint64`)** (plus petite unité monétaire), jamais des `double`.
4. **Les vues se rafraîchissent par signaux/slots Qt** (`transactionsChanged()`, `accountsChanged()`, `budgetsChanged()`).
5. **Indépendance vis-à-vis de Qt Widgets** : `src/models/` et `src/db/` n'incluent jamais Qt Widgets.

---

## 4. Contrats détaillés des couches

### 4.1 Couche `src/models/` — Énumérations et structures de données

#### `src/models/Enums.h` et `src/models/Enums.cpp`
```cpp
enum class AccountType { MobileMoney, Savings, Wallet, Bank, Other };
enum class CategoryKind { Income, Expense, Both };
enum class TransactionKind { Income, Expense };

QString toString(AccountType type);
AccountType accountTypeFromString(const QString &text, bool *ok = nullptr);

QString toString(CategoryKind kind);
CategoryKind categoryKindFromString(const QString &text, bool *ok = nullptr);

QString toString(TransactionKind kind);
TransactionKind transactionKindFromString(const QString &text, bool *ok = nullptr);
```
- Textes stockés en base :
  - `AccountType` : `"mobile_money"`, `"savings"`, `"wallet"`, `"bank"`, `"other"` (défaut sur texte inconnu : `AccountType::Other`, `*ok = false`).
  - `CategoryKind` : `"income"`, `"expense"`, `"both"` (défaut sur texte inconnu : `CategoryKind::Both`, `*ok = false`).
  - `TransactionKind` : `"income"`, `"expense"` (défaut sur texte inconnu : `TransactionKind::Expense`, `*ok = false`).

#### Structures (`Account.h`, `Category.h`, `Transaction.h`, `Budget.h`, `TransactionFilter.h`)
```cpp
struct Account
{
    int id = 0;
    QString name;
    AccountType type = AccountType::Other;
    qint64 initialBalance = 0;
    QString currency = QStringLiteral("XOF");
    QString color;
    int position = 0;
};

struct Category
{
    int id = 0;
    QString name;
    CategoryKind kind = CategoryKind::Both;
    QString color;
    QString icon;
};

struct Transaction
{
    int id = 0;
    int accountId = 0;
    int categoryId = 0;
    TransactionKind kind = TransactionKind::Expense;
    qint64 amount = 0;
    QDate date;
    QString description;
};

struct Budget
{
    int id = 0;
    QString name;
    qint64 limitAmount = 0;
    QString period = QStringLiteral("monthly");
    QDate startDate;
    bool active = true;
    QList<int> categoryIds;
};

struct TransactionFilter
{
    QString text;
    QDate fromDate;
    QDate toDate;
    int accountId = 0;
    int categoryId = 0;
    int kind = -1;
    qint64 minAmount = -1;
    qint64 maxAmount = -1;
};
```

---

### 4.2 Couche `src/db/` — `DatabaseManager`

```cpp
class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    bool open(const QString &databasePath = defaultDatabasePath());
    void close();
    bool isOpen() const;

    bool createSchema();
    bool resetAll();
    bool loadDemoData();

    QSqlDatabase database() const;
    QString lastError() const;

    static QString defaultDatabasePath();
};
```

---

### 4.3 Couche `src/db/` — Repositories

Chaque repository reçoit `DatabaseManager &` à la construction, utilise exclusivement des requêtes préparées (`prepare` + `bindValue`) et expose `QString lastError() const`.

```cpp
class AccountRepository
{
public:
    explicit AccountRepository(DatabaseManager &dbManager);

    bool insert(Account &account);
    bool update(const Account &account);
    bool remove(int id);
    bool findById(int id, Account &account) const;
    QList<Account> findAll() const;
    bool updatePositions(const QList<int> &orderedIds);
    QString lastError() const;
};

class CategoryRepository
{
public:
    explicit CategoryRepository(DatabaseManager &dbManager);

    bool insert(Category &category);
    bool update(const Category &category);
    bool remove(int id);
    bool findById(int id, Category &category) const;
    QList<Category> findAll() const;
    int defaultCategoryId() const;
    QString lastError() const;
};

class TransactionRepository
{
public:
    explicit TransactionRepository(DatabaseManager &dbManager);

    bool insert(Transaction &transaction);
    bool update(const Transaction &transaction);
    bool remove(int id);
    bool removeByAccount(int accountId);
    bool findById(int id, Transaction &transaction) const;
    QList<Transaction> find(const TransactionFilter &filter = TransactionFilter()) const;
    qint64 total(int accountId, TransactionKind kind) const;
    qint64 totalExpenses(const QList<int> &categoryIds, const QDate &fromDate, const QDate &toDate) const;
    QString lastError() const;
};

class BudgetRepository
{
public:
    explicit BudgetRepository(DatabaseManager &dbManager);

    bool insert(Budget &budget);
    bool update(const Budget &budget);
    bool remove(int id);
    bool findById(int id, Budget &budget) const;
    QList<Budget> findAll() const;
    QString lastError() const;
};
```

---

### 4.4 Couches `src/services/`, `src/qtmodels/` et `src/views/`

| Couche | Classes principales | Rôle |
|---|---|---|
| **`src/services/`** | `AccountService`, `TransactionService`, `BudgetService` | Logique métier, validation des entrées, calcul des soldes et des plafonds de budgets, signaux de mise à jour. |
| **`src/qtmodels/`** | `TransactionTableModel`, `TransactionFilterProxyModel`, `AccountListModel`, `BudgetModel` | Adaptateurs `QAbstractTableModel` / `QSortFilterProxyModel` connectés aux services. |
| **`src/views/`** | `MainWindow`, `TransactionView`, `TransactionDialog`, `AccountView`, `BudgetView` | Interface graphique Qt Widgets ; déclenche les services et écoute leurs signaux. |
