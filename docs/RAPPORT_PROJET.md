# Rapport de Projet : Ca$hfl00d (Groupe 08)

**Application de bureau de gestion financière personnelle en C++14 / Qt 5.12.12 / SQLite**

* **Groupe :** Groupe 08
* **Version logicielle :** `0.1.0`
* **Dépôt principal :** `https://github.com/urielhgb7-arch/cashflood`
* **Vidéo de démonstration Motion Design (Google Drive) :** `[À compléter : coller ici le lien de partage Google Drive de la vidéo MP4]`

---

## 1. Présentation de l'équipe (Groupe 08)

Le projet **Ca$hfl00d** a été porté par le **Groupe 08** selon une organisation combinant architecture centrale, développement des modules avancés et contribution aux écrans/recettes du socle :

| Membre (Nom & Prénom) | Rôle dans le projet | Missions et réalisations concrètes |
|---|---|---|
| **HOUEGBELO Uriel** | **L'Architecte & Développeur Principal** *(Architecture, intégration, socle technique & ensemble des modules avancés / bonus)* | **Architecture & Socle (`F6`, CI) :** configuration CMake/Qt (`CMakeLists.txt`, bibliothèque cœur `cashflood_core`), modèles typés (`src/models/`), `DatabaseManager` et migrations SQLite (`001` à `003`), dépôts DAO préparés (`src/db/`), orchestration `AppContext`, réinitialisation (`F6`), Zone de danger (`SettingsDialog`), suites de tests `ctest` (`5/5` en 32/64 bits), intégration Git/CI et diagrammes UML.<br>**UI/UX & Identité (`B1`) :** thème 60/30/10 Volt Chartreuse sur fond grainé (`ThemeManager`, `FloatingThemeButton`, icônes vectorielles `UiIcons`), Dock style macOS (`MacDockWidget`), Mode Discret (`Ctrl+H`), verrouillage PIN SHA-256 (`PinLockDialog`), palette visuelle `Ctrl+K` (`CommandPaletteDialog`) et calendrier `RichDateEdit`.<br>**Modules avancés & Bonus (`B2` à `B8`) :** tableau de bord décisionnel (`DashboardView`, Valeur Nette, Safe-to-Spend, Score santé), graphiques et analyses (`ChartsView`, `GitHubHeatmapWidget`, `SankeyFlowWidget`, projection FIRE), rapports PDF vectoriels (`ReportService`, `DocumentExportDialog`), import/export CSV/JSON (`ImportExportService`), règles automatiques `Si -> Alors` par glisser-déposer et tirelires actives, récurrences (`RecurrenceService`, `RecurringView`), dettes et prêts imputés sur compte ou dépense (`DebtService`, `DebtView`, `DebtInitialImpact`), bourse BRVM/Crypto live (`StockService`, `StockView`, `BrokerTickerWidget`, `ChartSkeletonWidget`), simulateur Trading/Crédit (`SimulatorWindow`) et lecteur audio/vidéo WMF/PiP (`MediaPlayerWidget`, `WmfMediaBackend`, `VideoPipOverlay`). |
| **HOUMBIE Daurice** | **Le Trésorier** *(Contribution socle Transactions `F1` & Recherche `F5`)* | Définition des cas fonctionnels et validation des écrans d'opérations (`F1` : création, édition, suppression, catégorisation) et des critères de recherche/filtrage (`F5` : texte, dates, compte, catégorie, montants), participation au modèle `TransactionTableModel`, tests manuels des saisies/cas limites et contribution à la section *Transactions* du manuel. |
| **FANDIGBE Marcus Digrand** | **Le Gardien** *(Contribution socle Comptes `F2`, Catégories `F3` & Budgets `F4`)* | Conception fonctionnelle des écrans comptes, catégories et budgets (`F2` à `F4`), suivi des règles métier de réorganisation et plafonds mensuels, vérification des cas de suppression de comptes/catégories utilisés et contribution à la section *Comptes & Budgets* du manuel. |
| **AHOSSI Arlette** | **Le Joaillier** *(Recette fonctionnelle, tests croisés & documentation)* | Rédaction et exécution de scénarios de tests manuels sur le socle `F1` à `F6`, tests croisés de navigation sur l'application, suivi des captures d'interface et relecture du manuel d'utilisation et du rapport final. |

---

## 2. Liste des fonctionnalités implémentées

### 2.1 Socle fonctionnel obligatoire (`F1` à `F6`)

| ID | Fonctionnalité | Description détaillée | Composants principaux |
|---|---|---|---|
| **F1** | **Gestion des transactions** | Création, modification, suppression et catégorisation d'opérations (`income` / `expense`), montant stocké en entier `qint64`, date ISO 8601, description et étiquettes multiples. Contrôle de solde disponible empêchant un compte de passer sous `0`. | `TransactionService`, `TransactionView`, `TransactionDialog`, `TransactionTableModel` |
| **F2** | **Gestion des comptes** | Création, modification, réorganisation (glisser-déposer et boutons Monter/Descendre) et suppression sécurisée de comptes (`MobileMoney`, `Savings`, `Wallet`, `Bank`, `Other`). | `AccountService`, `AccountView`, `AccountDialog`, `AccountListModel` |
| **F3** | **Gestion des catégories & règles** | Catégories typées (`Income`, `Expense`, `Both`) avec couleur et icône ; création de règles automatiques `Si -> Alors` par glisser-déposer d'un mot-clé sur une catégorie. | `CategoryService`, `CategoryView`, `CategoryDialog`, `CategoryTableModel` |
| **F4** | **Gestion des budgets** | Définition de plafonds de dépenses mensuels ou périodiques couvrant une ou plusieurs catégories, jauge de consommation en direct, alertes visuelles et notifications bureau (`>= 85 %` ou dépassement) et suivi de tirelires. | `BudgetService`, `BudgetView`, `BudgetDialog`, `BudgetTableModel` |
| **F5** | **Recherche et filtrage** | Filtrage combiné par texte, compte, type d'opération, catégorie, étiquette, plage de dates ou semaine ISO (`RichDateEdit`), et fourchette de montants min/max ; palette rapide `Ctrl+K`. | `TransactionFilter`, `TransactionFilterProxyModel`, `FilterBar`, `CommandPaletteDialog` |
| **F6** | **Réinitialisation & démo** | Remise à zéro atomique de la base SQLite (`resetAll()`) préservant la table `settings` et la catégorie système `Non catégorisé` (`id = 1`), et chargement optionnel d'un jeu de démonstration complet. Accessible en rouge dans `Outils ▼`, dans la **Zone de danger** de `Paramètres...` et via `Ctrl+K`. | `DatabaseManager`, `AppContext`, `MainWindow`, `SettingsDialog` |

### 2.2 Fonctionnalités avancées et bonus

* **Tableau de bord & indicateurs décisionnels (`DashboardView`)** : calcul du solde consolidé, **Reste à vivre quotidien** (*Safe-to-Spend*), **Score de santé financière (/100)**, **Valeur Nette** (`rawTotalBalance - dettes`) avec alerte visuelle lorsque les dépenses dépassent les revenus.
* **Graphiques interactifs (`ChartsView`)** :
  * Camembert de répartition par catégorie (`CategoryPieChart`) ;
  * Courbe d'évolution du solde (`BalanceLineChart`) ;
  * Histogrammes budgets vs dépenses (`BudgetBarChart`) et dettes vs créances (`DebtBarChart`) ;
  * **Heatmap d'activité annuelle type GitHub (53x7)** bicolore (vert pour excédent net, rouge pour jour déficitaire) (`GitHubHeatmapWidget`) ;
  * **Diagramme de flux Sankey** des revenus vers catégories et épargne (`SankeyFlowWidget`) ;
  * **Simulateur d'indépendance financière (FIRE)** paramétrable (épargne mensuelle, taux annuel, horizon).
* **Rapports PDF vectoriels & portabilité des données** :
  * Export PDF A4 vectoriel via `QPdfWriter` + `QPainter` (`ReportService::exportPeriodPdf`) filtrable par **plage de dates (`Début` / `Fin` ou semaine ISO)** et par **compte** (`DocumentExportDialog`, `ReportDialog`) ;
  * Import et export **CSV** (UTF-8, séparateur `;`) et **JSON** avec rapport de validation ligne par ligne (`ImportExportService`, `ImportExportDialog`).
* **Étiquettes colorées (`TagManagerDialog`)** : création, suppression et association multiple d'étiquettes colorées aux transactions (`tags`, `transaction_tags`).
* **Interface personnalisable & thèmes (`ThemeManager`, `SettingsView`, `MacDockWidget`)** :
  * Page **Paramètres** intégrée dans le Dock avec **3 thèmes visuels par mini-écrans** (`Volt Chartreuse`, `Saphir & Ivoire`, `Émeraude Studio`), intensité de texture grainée configurable et polices embarquées (`Outfit`, `DM Sans`, `IBM Plex Mono`) ;
  * Bascule **Thème Clair / Thème Sombre** (`Ctrl+T`) via le bouton lune flottant animé (`FloatingThemeButton`) ;
  * Barre de navigation inférieure en **Dock style macOS** à effet loupe cosinus (`MacDockWidget`) incluant l'accès direct aux paramètres ;
  * Cartes bordées unifiées et **regroupement automatique animé** (`AnimatedGroupCard`) sur les transactions (par Mois, Catégorie, Compte, Type) et sur le catalogue BRVM/Crypto, avec sélecteurs de montants `AmountStepperWidget` (`Min`/`Max`) ;
  * **Mode Discret (`Ctrl+H`)** masquant/floutant les montants et **Verrouillage PIN local** chiffré par SHA-256 salé (`PinLockDialog`).
* **Transferts entre comptes & virements automatiques (`TransferService`, `TransferDialog`)** : virement atomique compte source -> compte destination avec aperçu des soldes résultants sous garde solde non-négatif, exclusion des statistiques de dépenses (`is_transfer`) et programmation périodique automatique (`recurring_transfers`).
* **Transactions récurrentes et échéances (`RecurrenceService`, `RecurringView`)** : fréquences quotidienne, hebdomadaire, mensuelle et annuelle, rattrapage automatique (`generateDue()`) et radar du coût annuel des abonnements.
* **Dettes, créances & imputation des prêts (`DebtService`, `DebtView`)** :
  * Suivi des dettes (`Payable`) et créances (`Receivable`), paiements partiels ou totaux liés à un compte, et optimiseur de remboursement ;
  * À la création d'un prêt (`DebtEditDialog`), choix explicite via `DebtInitialImpact` (`CreditAccount` pour créditer le compte cible en revenu, `ExpenseAccount` pour débiter un compte en dépense sous garde `canAfford`, ou `None` pour suivi seul).
* **Suivi boursier, BRVM & Pôle Crypto (`StockService`, `StockView`, `BrokerTickerWidget`, `ChartSkeletonWidget`)** :
  * Cotations réelles via Yahoo Finance et RichBourse (BRVM, actions US/Europe, Crypto) avec repli automatique hors ligne (`FileQuoteProvider`) et protection anti-chevauchement (`m_inFlight`) ;
  * Ruban boursier défilant en continu 60 fps type broker (`BrokerTickerWidget`) avec pause au survol, molette et sélection au clic, plus tableaux fluides (`ScrollPerPixel`) préservant la position de défilement et colonne `Variation %` ;
  * Affichage instantané des bougies (`QCandlestickSeries`) et courbe rapide (`140 ms`) sur 8 horizons (`1h` à `Max`) avec graduations temporelles complètes sans troncature, chargement par **reconstruction squelette animée (`ChartSkeletonWidget`)**, polling rapide toutes les **2 secondes**, convertisseur multi-devises (`XOF`, `EUR`, `USD`, `GBP`) et alertes de seuil.
* **Simulateur Trading, Paiement & Crédit (`SimulatorWindow`)** : portefeuille virtuel isolé (`1 000 000 XOF`) permettant d'acheter/vendre aux cours réels et de calculer un échéancier de crédit ou placement sans modifier la base SQLite réelle.
* **Lecteur Audio / Vidéo WMF & Radio Web (`MediaPlayerWidget`, `WmfMediaBackend`, `VideoPipOverlay`)** : lecture multi-fichiers avec glisser-déposer, décodage natif Windows Media Foundation (32 bits et 64 bits), contrôles `-10 s / +10 s`, vitesse `0.5x..2x`, mode fenêtre vidéo détachable sur tout l'écran (PiP) et flux radio configurables.

---

## 3. Architecture du projet et diagrammes UML

### 3.1 Architecture en couches et technologies

L'application repose sur **C++14** et **Qt 5.12** (`Core`, `Gui`, `Widgets`, `Sql`, `Test`, `Charts`, `Network`, `PrintSupport`, `Multimedia`, `MultimediaWidgets`) compilés via `CMake` en deux cibles principales :
1. Une bibliothèque statique cœur **`cashflood_core`** regroupant `src/models/`, `src/db/`, `src/services/`, `src/qtmodels/`, `src/utils/` et `resources/resources.qrc` (testable sans interface graphique).
2. L'exécutable graphique **`Cashflood`** regroupant `src/main.cpp` et `src/views/`.

Flux strict des dépendances :
```text
src/views/ (Qt Widgets) -> src/qtmodels/ -> src/services/ (AppContext) -> src/db/ (Repositories + SQLite)
                                                |
                                                v
                                     src/models/ & src/utils/
```

Règles structurelles respectées :
* **Zéro SQL dans les vues** : toutes les requêtes passent par les dépôts dans `src/db/` via des requêtes préparées.
* **Montants entiers (`qint64`)** : aucune arithmétique flottante sur les soldes ou transactions.
* **Synchronisation réactive** : les vues se rafraîchissent uniquement via les signaux Qt (`transactionsChanged()`, `accountsChanged()`, `budgetsChanged()`, `quotesUpdated()`, `dataReset()`).

### 3.2 Base de données SQLite intégrée

Les migrations s'exécutent automatiquement au démarrage via `DatabaseManager::createSchema()` en s'appuyant sur `PRAGMA user_version` et `PRAGMA foreign_keys = ON` :
* **`001_init.sql` (v1)** : `accounts`, `categories` (avec catégorie protégée `id = 1`), `transactions`, `budgets`, `budget_categories`.
* **`002_extensions.sql` (v2)** : `tags`, `transaction_tags`, `recurring_transactions` (et colonne `recurring_id` sur `transactions`), `settings`.
* **`003_debts.sql` (v3)** : `debts`.
* **`004_transfers.sql` (v4)** : colonne `is_transfer` sur `transactions` et table `recurring_transfers` pour les virements automatiques.

### 3.3 Qualité, tests automatiques et CI

Cinq suites `Qt5::Test` exécutées par `ctest` valident la couche cœur sur Windows (MinGW 32 bits et 64 bits / MSVC) et Linux (Ubuntu 22.04) via GitHub Actions :
* `tst_database` (ouverture, migrations, `resetAll`, démo) ;
* `tst_models` (énumérations et structures) ;
* `tst_qtmodels` (modèles Qt et proxy de filtrage) ;
* `tst_services` (règles métiers comptes, transactions, budgets, récurrences, dettes/prêts, stats) ;
* `tst_smoke` (initialisation globale).

### 3.4 Diagramme de Cas d'Utilisation

#### 3.4.1 Version simplifiée (Vue macro)

![Diagramme de Cas d'Utilisation simplifié Ca$hfl00d (UML)](images/uc_simplifie.svg)

#### 3.4.2 Version détaillée (Socle F1 à F6 et modules bonus)

![Diagramme de Cas d'Utilisation détaillé Ca$hfl00d (UML)](images/uc_detaille.svg)

### 3.5 Diagramme de Classes

#### 3.5.1 Version simplifiée (Vue macro des couches)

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

#### 3.5.2 Version détaillée (Architecture complète)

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

### 3.6 Diagrammes de Séquences clés

#### 3.6.1 Version simplifiée (Flux nominal bout en bout)

```mermaid
sequenceDiagram
    actor U as Utilisateur
    participant UI as Interface Qt (Vues)
    participant Svc as Services Metier
    participant DB as Base SQLite

    U->>UI: Saisit une operation / action
    UI->>Svc: Valide regles metier (solde >= 0, budget, pret)
    alt Validation refusee
        Svc-->>UI: Retourne erreur explicite
        UI-->>U: Affiche avertissement / blocage
    else Validation acceptee
        Svc->>DB: Execute requete SQL preparee
        DB-->>Svc: Confirmation commit
        Svc-->>UI: Emet signal Qt (Changed)
        UI-->>U: Rafraichit soldes, tableaux et graphiques
    end
```

#### 3.6.2 Versions détaillées

##### Saisie d'une dépense avec garde de solde non-négatif
```mermaid
sequenceDiagram
    actor U as Utilisateur
    participant Dlg as TransactionDialog
    participant AccS as AccountService
    participant TxS as TransactionService
    participant BdgS as BudgetService
    participant Dash as DashboardView

    U->>Dlg: Saisit montant, compte, description
    Dlg->>Dlg: matchCategoryForDescription(desc)
    Dlg->>AccS: canAfford(accountId, amount)
    alt Solde compte insuffisant (< 0)
        AccS-->>Dlg: false (available)
        Dlg-->>U: Avertissement rouge "Solde insuffisant"
        U->>Dlg: Clique Enregistrer
        Dlg-->>U: QMessageBox blocage (refus de solde compte negatif)
    else Solde compte suffisant
        AccS-->>Dlg: true
        U->>Dlg: Clique Enregistrer
        Dlg->>TxS: add(tx)
        TxS->>TxS: validate(tx) & insert SQLite
        TxS-->>Dash: emit transactionsChanged()
        TxS->>BdgS: checkBudgetsForCategory(catId, date)
        BdgS-->>Dash: emit budgetExceeded() si plafond franchi
        Dash->>Dash: Recalcule Valeur Nette (rawTotalBalance - dettes)
        Dash-->>U: Affiche solde >= 0, Heatmap rouge/vert & alerte si depenses > gains
    end
```

#### Export PDF vectoriel par plage et par compte
```mermaid
sequenceDiagram
    actor U as Utilisateur
    participant Dock as MacDockWidget
    participant MW as MainWindow
    participant Exp as DocumentExportDialog
    participant Cal as RichDateEdit
    participant Rep as ReportService
    participant Stat as StatisticsService
    participant PDF as QPdfWriter / QPainter

    U->>Dock: Clique bouton "Exports PDF / CSV"
    Dock->>MW: emit utilityTriggered("export")
    MW->>Exp: exec()
    U->>Cal: Choisit Debut (ou semaine Sxx) et Fin
    Cal-->>Exp: dateChanged / weekRangeSelected
    U->>Exp: Choisit Compte puis clique "Generer PDF..."
    Exp->>Rep: exportPeriodPdf(from, to, path, accountId, label)
    Rep->>Stat: periodSummary(from, to, accountId)
    Stat-->>Rep: MonthlySummary (income, expenses, net, topExpenses)
    Rep->>PDF: Dessine Logo F, 3 cartes KPI, tableaux & barres progression
    PDF-->>Rep: Fichier A4 ecrit sur disque
    Rep-->>Exp: true
    Exp-->>U: Notification PC + confirmation chemin PDF
```

#### Création d'un prêt avec imputation sur un compte ou en dépense
```mermaid
sequenceDiagram
    actor U as Utilisateur
    participant Dlg as DebtEditDialog
    participant AccS as AccountService
    participant DebtS as DebtService
    participant TxS as TransactionService
    participant DB as SQLite

    U->>Dlg: Choisit type (Dette / Creance) et montant
    Dlg->>Dlg: Synchronise impact par defaut (CreditAccount / ExpenseAccount)
    U->>Dlg: Choisit impact, compte cible et categorie compatible
    alt Impact = ExpenseAccount et solde compte insuffisant
        Dlg->>AccS: canAfford(accountId, totalAmount)
        AccS-->>Dlg: false
        Dlg-->>U: QMessageBox blocage (solde compte insuffisant)
    else Validation OK
        U->>Dlg: Clique Enregistrer
        Dlg->>DebtS: addWithInitialMovement(debt, impact, accountId, categoryId)
        opt impact != None
            DebtS->>TxS: add(tx initiale Income ou Expense)
            TxS->>DB: INSERT INTO transactions
        end
        DebtS->>DB: INSERT INTO debts
        DebtS-->>Dlg: true
        Dlg-->>U: Rafraichit tableau Dettes, KPI et soldes comptes
    end
```

*(Voir aussi les séquences Bourse/Simulateur et Lecteur WMF/PiP dans [`docs/DIAGRAMMES_SEQUENCES.md`](DIAGRAMMES_SEQUENCES.md).)*

---

## 4. Manuel d'utilisation

### 4.1 Prérequis et installation

* **Système :** Windows 10/11 (32 bits ou 64 bits) ou Linux (Ubuntu 22.04+).
* **Dépendances de compilation :** Qt `5.12.12` (`Core`, `Gui`, `Widgets`, `Sql`, `Test`, `Charts`, `Network`, `PrintSupport`, `Multimedia`, `MultimediaWidgets`), compilateur C++14 (MinGW 7.3.0 / MSVC 2017+ / GCC 7+), CMake `>= 3.12`.
* **Ouverture directe dans Qt Creator :**
  1. Lancer **Qt Creator** et ouvrir `CMakeLists.txt` à la racine du dossier projet (`cashflood/`).
  2. Sélectionner le kit `Desktop Qt 5.12.12 MinGW 64-bit` (ou `32-bit`), choisir un répertoire de compilation vide, puis cliquer sur **Configurer le projet**.
  3. Cliquer sur le bouton **Exécuter** (ou `Ctrl+R`) pour compiler et lancer `Cashflood`.
* **Compilation rapide en ligne de commande (Windows 64 bits PowerShell) :**
```powershell
$env:PATH = "D:\Qt\5.12.12\mingw73_64\bin;D:\Qt\Tools\mingw730_64\bin;D:\Qt\Tools\CMake_64\bin;" + $env:PATH
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
$env:QT_QPA_PLATFORM = "offscreen"
ctest --test-dir build --output-on-failure
Start-Process ".\build\Cashflood.exe"
```

### 4.2 Premier lancement et données de démonstration

Au premier lancement, Ca$hfl00d crée automatiquement sa base SQLite locale dans le dossier utilisateur (`QStandardPaths::AppDataLocation`). Aucun compte en ligne n'est nécessaire :
1. Pour explorer immédiatement l'application avec des opérations réalistes, ouvrir **`Outils -> Charger les données de démonstration`** (ou cliquer sur le bouton dédié sur l'écran d'accueil).
2. Pour effectuer une action irréversible (remise à zéro, écrasement par les données démo, suppression des règles/tirelires ou suppression du code PIN), trois accès directs existent :
   * Dans le menu **`Outils ▼`** (en haut à droite) : cliquer directement sur l'entrée rouge **`Réinitialiser toutes les données...`** ou sur l'entrée rouge **`Zone de danger...`** ;
   * Dans **`Outils -> Paramètres...`** : descendre dans l'encadré rouge **`Zone de danger`** qui regroupe les 4 actions destructrices (`Réinitialiser toutes les données...`, `Écraser par les données démo...`, `Effacer règles auto & tirelires...`, `Supprimer le code PIN...`), chacune protégée par une confirmation explicite (et vérification du code PIN actuel pour sa suppression) ;
   * Via la palette rapide **`Ctrl+K`** en tapant `danger` ou `réinitialiser`.
3. Pour protéger l'accès au poste, activer un code secret via **`Outils -> Verrouillage PIN local...`**.

### 4.3 Navigation et interface principale

* **Dock inférieur style macOS :** permet d'ouvrir les 10 écrans principaux (`Accueil`, `Opérations`, `Comptes`, `Catégories`, `Budgets`, `Échéances`, `Dettes`, `Analyses`, `Bourse / Crypto`, `Paramètres`) et les 4 utilitaires à droite (`Exports PDF / CSV`, `Simulateur`, `Lecteur Média`, `Palette Ctrl+K`).
* **Barre supérieure :**
  * **Recherche rapide (`Ctrl+K`)** : filtre les écrans, actifs boursiers et actions rapides, ou saisit une opération express (ex. `-4500 transport` puis `Entrée`).
  * **Solde consolidé & Mode Discret (`Ctrl+H`)** : masque ou affiche les montants sensibles.
  * **`Transférer`** : ouvre le dialogue de virement immédiat ou automatique entre deux comptes.
  * **`+ Ajouter`** : ouvre la fenêtre de saisie rapide d'une transaction.
  * **Bouton Lune / Soleil (`Ctrl+T`)** : bascule entre thème clair et thème sombre.

### 4.4 Utilisation des modules clés

1. **Ajouter / modifier / filtrer / regrouper une transaction (`Opérations`) :**
   * Cliquer sur **`+ Ajouter`**, choisir `Dépense` ou `Revenu`, saisir le montant, le compte, la catégorie, les étiquettes et la date (via le calendrier `RichDateEdit` gérant année, mois, semaine ISO `S01..S53` et jour).
   * Une dépense supérieure au solde du compte sélectionné est bloquée pour éviter tout solde négatif incohérent.
   * La barre `FilterBar` permet de filtrer par texte, compte, type (y compris `Virements`), ou d'ouvrir les filtres avancés (catégorie, étiquette, période, bornes `Min` / `Max` à boutons `-` / `+`).
   * Utiliser la barre **`Organiser par :`** (`Mois`, `Catégorie`, `Compte`, `Type`, `Liste simple`) pour regrouper visuellement les opérations par blocs colorés dépliables.
2. **Gérer comptes, transferts, catégories et règles automatiques (`Comptes`, `Catégories`) :**
   * Créer des comptes (Mobile Money, Épargne, Portefeuille, Banque) et ajuster leur ordre d'affichage avec la souris ou `Monter` / `Descendre`.
   * Cliquer sur **`Transférer`** pour déplacer des fonds d'un compte source vers un compte cible avec aperçu des soldes résultants, ou programmer un **virement automatique** périodique.
   * Dans `Catégories`, glisser un mot-clé depuis la liste de gauche vers une catégorie pour automatiser le classement des futures opérations contenant ce mot-clé.
3. **Suivre budgets, échéances, prêts et paramètres visuels (`Budgets`, `Échéances`, `Dettes`, `Paramètres`) :**
   * Fixer un plafond mensuel sur une ou plusieurs catégories ; une alerte s'affiche à partir de `85 %` et en cas de dépassement.
   * Dans `Dettes`, lors de la création d'un prêt, choisir si le montant doit **créditer un compte**, **débiter un compte en dépense** ou rester en **suivi seul**.
   * Dans **`Paramètres`** (icône engrenage du Dock), choisir un des 3 thèmes visuels (`Volt Chartreuse`, `Saphir & Ivoire`, `Émeraude Studio`) via les mini-écrans d'aperçu, régler le grain de fond, la devise et gérer la `Zone de danger`.
4. **Exporter un rapport PDF, CSV ou JSON :**
   * Cliquer sur **Exports PDF / CSV** dans le Dock, sélectionner la date de **Début** (ou une semaine `Sxx`), la date de **Fin** et le **Compte** cible, puis cliquer sur **`Générer PDF...`**, **`Exporter CSV...`** ou **`Exporter JSON...`**.
5. **Bourse, Simulateur et Lecteur Média :**
   * Consulter les cours live et historiques (BRVM, Actions, Crypto) dans `Bourse / Crypto` avec conversion automatique en `XOF` / `EUR` / `USD`.
   * Ouvrir le **Simulateur** pour tester des ordres d'achat/vente virtuels (`1 000 000 XOF` fictifs) ou des calculs de crédit.
   * Glisser des fichiers audio/vidéo dans la barre multimédia inférieure et cliquer sur le bouton **PiP** pour détacher la fenêtre vidéo.

### 4.5 Raccourcis clavier utiles

| Raccourci | Action |
|---|---|
| `Ctrl+K` | Ouvrir la palette de recherche et saisie rapide |
| `Ctrl+H` | Activer ou désactiver le Mode Discret |
| `Ctrl+T` | Basculer entre le thème Clair et le thème Sombre |
| `F1` | Afficher le guide rapide des consignes |
| `Échap` | Fermer la fenêtre ou palette active |

---

## 5. Vidéo de démonstration Motion Design (Google Drive)

Une courte vidéo motion design (20 à 30 secondes) résume les écrans, l'identité visuelle Volt Chartreuse et les scénarios clés (saisie contrôlée, graphiques, bourse/simulateur, export PDF) pour accompagner la présentation du rapport :

* **Lien de lecture en ligne (Google Drive) :** `[À compléter : https://drive.google.com/file/d/.../view?usp=sharing]`
* **Format conseillé :** MP4 (H.264, 1280x720, < 5 Mo) avec partage activé en mode *« Tous les utilisateurs disposant du lien peuvent consulter »*.
