# Diagramme de Cas d'Utilisation : Ca$hfl00d

Vue fonctionnelle complète du socle obligatoire (**F1 à F6**) et des modules avancés (**B1 à B8**) de **Ca$hfl00d**.
Voir également la vue consolidée [`DIAGRAMMES_UML.md`](DIAGRAMMES_UML.md) et l'architecture des couches [`ARCHITECTURE.md`](ARCHITECTURE.md).

## 1. Version simplifiée (Vue macro)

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

## 2. Version détaillée

### Acteurs du système

| Acteur | Rôle |
|---|---|
| **Utilisateur** | Gère ses comptes, saisit ses opérations et prêts, suit ses budgets/dettes, consulte les analyses et génère ses exports. |
| **Base SQLite locale** | Stocke de manière atomique et persistante les tables (`accounts`, `categories`, `transactions`, `budgets`, `debts`, `recurring_transactions`, `tags`, `settings`). |
| **APIs externes (Yahoo / RichBourse / Radio)** | Fournissent en option les cours boursiers/BRVM/crypto et flux radio web (avec repli hors ligne `FileQuoteProvider`). |
| **Moteur OS (PDF / WMF)** | Assure le rendu PDF vectoriel (`QPdfWriter`) et le décodage audio/vidéo natif Windows Media Foundation (`WmfMediaBackend`). |

## Diagramme UML (Mermaid)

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
        UC_DEBT("Gerer Dettes, Prets (Compte/Depense)\n& Optimiseur")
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
    UC_DEBT -. "<<include>>\ncrediter ou debiter compte" .-> UC_TX
    UC_REC -. "<<include>>\ngenerer echeance" .-> UC_TX

    UC_TX --- DB
    UC_ACC --- DB
    UC_BDG --- DB
    UC_DEBT --- DB
    UC_STK --- API
    UC_EXP --- OS
    UC_MED --- OS
```

## Fiches détaillées des principaux cas d'utilisation

| Identifiant | Cas d'utilisation | Préconditions | Scénario nominal | Postconditions / Règles |
|---|---|---|---|---|
| **CU-01 (F1)** | Saisir une transaction contrôlée | Au moins 1 compte et 1 catégorie existent | L'utilisateur choisit Dépense/Revenu via le slider, sélectionne un compte, saisit montant/date/description et valide. | `AccountService::canAfford()` interdit de faire passer un compte sous `0 XOF` ; la transaction est persistée, les budgets sont réévalués et un avertissement apparaît si dépenses > gains. |
| **CU-02 (F3)** | Créer une règle Si -> Alors | Catégories créées | L'utilisateur glisse un mot-clé depuis la banque sur une catégorie cible dans `CategoryView`. | La règle est sauvegardée dans `settings` ; toute saisie future contenant ce mot-clé présélectionne la catégorie cible. |
| **CU-03 (B6)** | Exporter un rapport PDF sur plage/compte | Données présentes dans SQLite | L'utilisateur ouvre `DocumentExportDialog` (Dock) ou `ReportDialog`, choisit `Début`, `Fin` (ou semaine ISO) et un `Compte` (ou tous). | `ReportService::exportPeriodPdf` interroge `StatisticsService::periodSummary` et dessine un A4 vectoriel complet via `QPainter`. |
| **CU-04 (B7)** | Simuler un ordre Trading | Cours chargé dans `StockService` | L'utilisateur ouvre `SimulatorWindow`, choisit actif, quantité, frais et clique `Acheter` ou `Vendre`. | Le portefeuille virtuel (`1 000 000 XOF`) évolue sans jamais impacter la base SQLite réelle. |
| **CU-05 (B8)** | Lire une vidéo locale ou radio | Fichiers locaux ou flux web | L'utilisateur glisse des fichiers MP4/MKV/MP3 dans `MediaPlayerWidget` ou choisit une station. | `WmfMediaBackend` décode la vidéo/audio nativement sous Windows et permet le mode PiP détachable + contrôles `±10 s` / vitesse. |
| **CU-06 (B2)** | Créer un prêt / dette imputé | Au moins 1 compte créé | L'utilisateur ouvre `DebtEditDialog`, choisit le type (dette/créance), l'impact (`Créditer un compte`, `Débiter comme dépense` ou `Suivi seul`), le compte et la catégorie. | `DebtService::addWithInitialMovement` crée la transaction initiale correspondante (`Income` ou `Expense` avec contrôle `canAfford`) puis enregistre le prêt dans `debts`. |
