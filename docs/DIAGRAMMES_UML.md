# Architecture & Diagrammes UML détaillés : Ca$hfl00d

Ce document présente l'architecture logicielle et comportementale complète de **Ca$hfl00d** (C++14 / Qt 5.12.12 / SQLite) à travers trois vues complémentaires (également disponibles en fichiers séparés : [`DIAGRAMME_CAS_UTILISATION.md`](DIAGRAMME_CAS_UTILISATION.md), [`DIAGRAMME_CLASSES.md`](DIAGRAMME_CLASSES.md) et [`DIAGRAMMES_SEQUENCES.md`](DIAGRAMMES_SEQUENCES.md)) :
1. **Diagramme de Cas d'Utilisation** (socle F1 à F6 et modules bonus).
2. **Diagramme de Classes** (couches Modèles, Dépôts SQLite, Services, Modèles Qt et Vues).
3. **Diagrammes de Séquences** (transaction contrôlée, export PDF vectoriel par plage/compte, bourse & simulateur, lecteur multimédia WMF/PiP, imputation de prêt sur compte ou en dépense).

---

## 1. Diagramme de Cas d'Utilisation

### Version simplifiée (Vue macro)

```mermaid
flowchart LR
    U(["Utilisateur"])
    SYS(["Base SQLite & OS"])

    UC1("Gerer Comptes & Soldes")
    UC2("Saisir & Filtrer Transactions")
    UC3("Gerer Categories & Budgets")
    UC4("Suivre Dettes, Prets & Echeances")
    UC5("Consulter Analyses, Bourse & Simulateur")
    UC6("Exporter PDF/CSV/JSON & Reinitialiser")

    U --> UC1
    U --> UC2
    U --> UC3
    U --> UC4
    U --> UC5
    U --> UC6

    UC1 --- SYS
    UC2 --- SYS
    UC3 --- SYS
    UC4 --- SYS
    UC6 --- SYS
```

### Version détaillée

#### Acteurs du système
| Acteur | Rôle |
|---|---|
| **Utilisateur** | Gère ses comptes, saisit ses opérations, suit ses budgets/dettes, consulte les analyses et génère ses exports. |
| **Base SQLite locale** | Stocke de manière atomique et persistante les tables (`accounts`, `categories`, `transactions`, `budgets`, `debts`, `recurring_transactions`, `tags`, `settings`). |
| **APIs externes (Yahoo / RichBourse / Radio)** | Fournissent en option les cours boursiers/BRVM/crypto et flux radio web (avec repli hors ligne `FileQuoteProvider`). |
| **Moteur OS (PDF / WMF)** | Assure le rendu PDF vectoriel (`QPdfWriter`) et le décodage audio/vidéo natif Windows Media Foundation (`WmfMediaBackend`). |

```mermaid
flowchart LR
    U(["Utilisateur"])
    DB(["Base SQLite"])
    API(["APIs Bourse / Crypto / Radio"])
    OS(["Moteur PDF & Media OS"])

    subgraph Core["Socle Obligatoire (F1 a F6)"]
        UC_TX("F1 : Gerer les Transactions\n(Creer, modifier, supprimer, etiquettes)")
        UC_ACC("F2 : Gerer les Comptes\n(Soldes >= 0, reordonner)")
        UC_CAT("F3 : Gerer Categories & Regles\n(Glisser-Deposer Si -> Alors)")
        UC_BDG("F4 : Suivre Budgets & Tirelires\n(Plafonds et alertes)")
        UC_FLT("F5 : Rechercher & Filtrer\n(Palette Ctrl+K, RichDateEdit)")
        UC_RST("F6 : Reinitialiser / Charger Demo")
    end

    subgraph Bonus["Modules Avances & Bonus"]
        UC_DASH("Consulter Dashboard, Valeur Nette\n& Heatmap Bicolore")
        UC_DEBT("Gerer Dettes & Optimiseur")
        UC_REC("Planifier Echeances & Radar")
        UC_ANA("Analyser Sankey & Projection FIRE")
        UC_STK("Suivre Bourse BRVM, Crypto\n& Alertes de seuils")
        UC_SIM("Utiliser Simulateur Trading\n& Credit/Placement")
        UC_EXP("Exporter PDF Vectoriel / CSV / JSON\n(Plage Debut/Fin + Compte)")
        UC_MED("Lire Audio/Video WMF, Radio\n& Mode PiP Detachable")
        UC_SEC("Activer Code PIN & Mode Discret")
    end

    U --> UC_TX
    U --> UC_ACC
    U --> UC_CAT
    U --> UC_BDG
    U --> UC_FLT
    U --> UC_RST
    U --> UC_DASH
    U --> UC_DEBT
    U --> UC_REC
    U --> UC_ANA
    U --> UC_STK
    U --> UC_SIM
    U --> UC_EXP
    U --> UC_MED
    U --> UC_SEC

    UC_TX -. "<<include>>\nverifier solde >= 0" .-> UC_ACC
    UC_TX -. "<<extend>>\ncategorisation auto" .-> UC_CAT
    UC_TX -. "<<extend>>\nalerte plafond" .-> UC_BDG
    UC_DEBT -. "<<include>>\nimpacter compte" .-> UC_TX
    UC_REC -. "<<include>>\ngenerer echeance" .-> UC_TX

    UC_TX --- DB
    UC_ACC --- DB
    UC_BDG --- DB
    UC_DEBT --- DB
    UC_STK --- API
    UC_EXP --- OS
    UC_MED --- OS
```

### Fiches détaillées des principaux cas d'utilisation

| Identifiant | Cas d'utilisation | Préconditions | Scénario nominal | Postconditions / Règles |
|---|---|---|---|---|
| **CU-01 (F1)** | Saisir une transaction contrôlée | Au moins 1 compte et 1 catégorie existent | L'utilisateur choisit Dépense/Revenu via le slider, sélectionne un compte, saisit montant/date/description et valide. | `AccountService::canAfford()` interdit de faire passer un compte sous `0 XOF` ; la transaction est persistée, les budgets sont réévalués et un avertissement apparaît si dépenses > gains. |
| **CU-02 (F3)** | Créer une règle Si -> Alors | Catégories créées | L'utilisateur glisse un mot-clé depuis la banque sur une catégorie cible dans `CategoryView`. | La règle est sauvegardée dans `settings` ; toute saisie future contenant ce mot-clé présélectionne la catégorie cible. |
| **CU-03 (B6)** | Exporter un rapport PDF sur plage/compte | Données présentes dans SQLite | L'utilisateur ouvre `DocumentExportDialog` (Dock) ou `ReportDialog`, choisit `Début`, `Fin` (ou semaine ISO) et un `Compte` (ou tous). | `ReportService::exportPeriodPdf` interroge `StatisticsService::periodSummary` et dessine un A4 vectoriel complet via `QPainter`. |
| **CU-04 (B7)** | Simuler un ordre Trading | Cours chargé dans `StockService` | L'utilisateur ouvre `SimulatorWindow`, choisit actif, quantité, frais et clique `Acheter` ou `Vendre`. | Le portefeuille virtuel (`1 000 000 XOF`) évolue sans jamais impacter la base SQLite réelle. |
| **CU-05 (B8)** | Lire une vidéo locale ou radio | Fichiers locaux ou flux web | L'utilisateur glisse des fichiers MP4/MKV/MP3 dans `MediaPlayerWidget` ou choisit une station. | `WmfMediaBackend` décode la vidéo/audio nativement sous Windows et permet le mode PiP détachable + contrôles `±10 s` / vitesse. |
| **CU-06 (B2)** | Créer un prêt / dette imputé | Au moins 1 compte créé | L'utilisateur ouvre `DebtEditDialog`, choisit le type (dette/créance), l'impact (`Créditer un compte`, `Débiter comme dépense` ou `Suivi seul`), le compte et la catégorie. | `DebtService::addWithInitialMovement` crée la transaction initiale correspondante (`Income` ou `Expense` avec contrôle `canAfford`) puis enregistre le prêt dans `debts`. |

---

## 2. Diagramme de Classes (Architecture en couches)

L'application applique une séparation stricte **Vues (`src/views/`) -> Modèles Qt (`src/qtmodels/`) -> Services (`src/services/`) -> Dépôts (`src/db/`) -> SQLite**. Aucune vue ne contient de requête SQL.

### Version simplifiée (Vue macro)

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

### Version détaillée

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

    class DebtService {
        +add(debt) bool
        +addWithInitialMovement(debt, impact, accountId, categoryId) bool
        +recordPayment(debtId, paymentAmount, accountId, categoryId, date) bool
        +summary(today) DebtSummary
        +dueSoonOrOverdue(today, withinDays) QList~Debt~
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

---

## 3. Diagrammes de Séquences

### Version simplifiée (Flux nominal bout en bout)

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

### Versions détaillées

#### Séquence 1 : Ajout d'une dépense avec garde de solde non-négatif & alertes Valeur Nette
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

### Séquence 2 : Export PDF vectoriel par plage Début / Fin et Compte depuis le Dock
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

### Séquence 3 : Actualisation live Bourse / Crypto & Passage d'ordre Simulateur
```mermaid
sequenceDiagram
    actor U as Utilisateur
    participant Sim as SimulatorWindow
    participant Stk as StockService
    participant Prov as HttpQuoteProvider / FileQuoteProvider

    U->>Sim: Ouvre Simulateur et choisit actif (ex. SNTS.BRVM / BTC-USD)
    Sim->>Stk: refresh(symbol, Days30)
    Stk->>Prov: Requete JSON / CSV + conversion devise (XOF/EUR/USD)
    alt Connexion active
        Prov-->>Stk: Cours live convertis
    else Hors ligne
        Prov-->>Stk: Repli FileQuoteProvider local
    end
    Stk-->>Sim: emit quotesUpdated()
    Sim->>Sim: Met a jour m_unitPriceLabel & m_orderPreviewLabel
    U->>Sim: Saisit Qte, Frais (%) et clique "Acheter (Payer)"
    Sim->>Sim: Verifie m_cash >= totalCost, debite portefeuille virtuel uniquement
    Sim-->>U: Met a jour KPI, tableau Positions et Historique ordres
```

### Séquence 4 : Lecture Vidéo / Audio locale Windows Media Foundation (WMF) & PiP
```mermaid
sequenceDiagram
    actor U as Utilisateur
    participant MP as MediaPlayerWidget
    participant WMF as WmfMediaBackend
    participant Aud as QAudioOutput
    participant PiP as VideoPipOverlay

    U->>MP: Glisse ou ouvre plusieurs fichiers (MP4, MKV, MP3...)
    MP->>WMF: openFile(path)
    WMF->>WMF: MFCreateSourceReaderFromURL (flux audio PCM + video RGB32)
    WMF->>Aud: Ouvre flux audio natif Windows
    WMF-->>MP: Pret (duree totale + 1ere image)
    U->>MP: Clique PiP detachable
    MP->>PiP: Detache fenetre video redimensionnable sur tout l'ecran
    loop Chaque trame
        WMF-->>PiP: frameReady(QImage)
        WMF-->>MP: positionChanged(ms)
    end
    U->>MP: Clique -10s / +10s ou Vitesse (0.5x..2x)
    MP->>WMF: seek(pos +- 10000) / setPlaybackRate(rate)
```

### Séquence 5 : Création d'un prêt avec imputation sur un compte ou en dépense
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
