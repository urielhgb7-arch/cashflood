# Diagramme de Cas d'Utilisation : Ca$hfl00d

Vue fonctionnelle complète du socle obligatoire (**F1 à F6**) et des modules avancés (**B1 à B8**) de **Ca$hfl00d**.
Voir également la vue consolidée [`DIAGRAMMES_UML.md`](DIAGRAMMES_UML.md) et l'architecture des couches [`ARCHITECTURE.md`](ARCHITECTURE.md).

## 1. Version simplifiée (Vue macro)

![Diagramme de Cas d'Utilisation simplifié Ca$hfl00d (UML)](images/uc_simplifie.svg)

## 2. Version détaillée

### Acteurs du système

| Acteur | Rôle |
|---|---|
| **Utilisateur** | Gère ses comptes, saisit ses opérations et prêts, suit ses budgets/dettes, consulte les analyses et génère ses exports. |
| **Base SQLite locale** | Stocke de manière atomique et persistante les tables (`accounts`, `categories`, `transactions`, `budgets`, `debts`, `recurring_transactions`, `tags`, `settings`). |
| **APIs externes (Yahoo / RichBourse / Radio)** | Fournissent en option les cours boursiers/BRVM/crypto et flux radio web (avec repli hors ligne `FileQuoteProvider`). |
| **Moteur OS (PDF / WMF)** | Assure le rendu PDF vectoriel (`QPdfWriter`) et le décodage audio/vidéo natif Windows Media Foundation (`WmfMediaBackend`). |

## Diagramme UML (Cas d'Utilisation complet avec acteurs UML)

![Diagramme de Cas d'Utilisation détaillé Ca$hfl00d (UML)](images/uc_detaille.svg)

## Fiches détaillées des principaux cas d'utilisation

| Identifiant | Cas d'utilisation | Préconditions | Scénario nominal | Postconditions / Règles |
|---|---|---|---|---|
| **CU-01 (F1)** | Saisir une transaction contrôlée | Au moins 1 compte et 1 catégorie existent | L'utilisateur choisit Dépense/Revenu via le slider, sélectionne un compte, saisit montant/date/description et valide. | `AccountService::canAfford()` interdit de faire passer un compte sous `0 XOF` ; la transaction est persistée, les budgets sont réévalués et un avertissement apparaît si dépenses > gains. |
| **CU-02 (F3)** | Créer une règle Si -> Alors | Catégories créées | L'utilisateur glisse un mot-clé depuis la banque sur une catégorie cible dans `CategoryView`. | La règle est sauvegardée dans `settings` ; toute saisie future contenant ce mot-clé présélectionne la catégorie cible. |
| **CU-03 (B6)** | Exporter un rapport PDF sur plage/compte | Données présentes dans SQLite | L'utilisateur ouvre `DocumentExportDialog` (Dock) ou `ReportDialog`, choisit `Début`, `Fin` (ou semaine ISO) et un `Compte` (ou tous). | `ReportService::exportPeriodPdf` interroge `StatisticsService::periodSummary` et dessine un A4 vectoriel complet via `QPainter`. |
| **CU-04 (B7)** | Simuler un ordre Trading | Cours chargé dans `StockService` | L'utilisateur ouvre `SimulatorWindow`, choisit actif, quantité, frais et clique `Acheter` ou `Vendre`. | Le portefeuille virtuel (`1 000 000 XOF`) évolue sans jamais impacter la base SQLite réelle. |
| **CU-05 (B8)** | Lire une vidéo locale ou radio | Fichiers locaux ou flux web | L'utilisateur glisse des fichiers MP4/MKV/MP3 dans `MediaPlayerWidget` ou choisit une station. | `WmfMediaBackend` décode la vidéo/audio nativement sous Windows et permet le mode PiP détachable + contrôles `±10 s` / vitesse. |
| **CU-06 (B2)** | Créer un prêt / dette imputé | Au moins 1 compte créé | L'utilisateur ouvre `DebtEditDialog`, choisit le type (dette/créance), l'impact (`Créditer un compte`, `Débiter comme dépense` ou `Suivi seul`), le compte et la catégorie. | `DebtService::addWithInitialMovement` crée la transaction initiale correspondante (`Income` ou `Expense` avec contrôle `canAfford`) puis enregistre le prêt dans `debts`. |
