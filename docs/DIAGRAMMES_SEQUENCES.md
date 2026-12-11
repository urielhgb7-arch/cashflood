# Diagrammes de Séquences : Ca$hfl00d

Les cinq scénarios comportementaux clés de l'application **Ca$hfl00d**.
Voir également [`DIAGRAMMES_UML.md`](DIAGRAMMES_UML.md) et [`ARCHITECTURE.md`](ARCHITECTURE.md).

## 1. Version simplifiée (Flux nominal bout en bout)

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

## 2. Versions détaillées

### Séquence 1 : Ajout d'une dépense avec garde de solde non-négatif & alertes Valeur Nette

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

## Séquence 2 : Export PDF vectoriel par plage Début / Fin et Compte depuis le Dock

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

## Séquence 3 : Actualisation live Bourse / Crypto & Passage d'ordre Simulateur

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

## Séquence 4 : Lecture Vidéo / Audio locale Windows Media Foundation (WMF) & PiP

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

## Séquence 5 : Création d'un prêt avec imputation sur un compte ou en dépense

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
