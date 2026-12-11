# Ca$hfl00d

Application de bureau de **gestion financière personnelle** développée en C++/Qt 5 avec base de données SQLite locale intégrée (**Groupe 08**).

Ca$hfl00d centralise la tenue de comptes, le suivi des dépenses et revenus, les budgets, les dettes, les échéances récurrentes, l'analyse visuelle (Heatmap GitHub, flux Sankey, projection FIRE), la bourse BRVM et crypto en direct, un simulateur de trading/crédit, un lecteur audio/vidéo détachable et l'export de rapports PDF/CSV/JSON.

---

## 1. Prérequis avant installation

### Pour compiler et exécuter depuis les sources
| Composant | Version / Détail | Remarque |
|---|---|---|
| **Système d'exploitation** | Windows 10 / 11 (64 bits ou 32 bits) ou Linux (Ubuntu 22.04+) | Compatible 32 bits et 64 bits |
| **Qt** | **Qt 5.12.12** (recommandé, aligné avec la CI) ou Qt 5.12+ | Modules requis : `Core`, `Gui`, `Widgets`, `Sql`, `Test`, `Charts`, `Network`, `PrintSupport`, `Multimedia`, `MultimediaWidgets` |
| **Compilateur C++14** | Windows : MinGW 7.3.0 (64 ou 32 bits) ou MSVC 2017+<br>Linux : GCC 7+ ou Clang | Standard `CMAKE_CXX_STANDARD 14` |
| **Outil de build** | **CMake >= 3.12** et Git | IDE optionnel : Qt Creator |

### Dépendances système sous Linux (Ubuntu / Debian)
```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git libgl1-mesa-dev libglu1-mesa-dev libfontconfig1 libxkbcommon0
```
*(Si vous utilisez les paquets Qt de la distribution à la place de Qt 5.12 officiel, ajoutez `qtbase5-dev libqt5charts5-dev qtmultimedia5-dev libqt5sql5-sqlite`.)*

### Dépendances runtime sous Windows
- **Aucune installation externe requise** : SQLite est géré par `QtSql`, le décodage audio/vidéo local utilise **Windows Media Foundation** (`ole32`, `mfuuid`, `mfplat`, `mfreadwrite`) nativement sans pack de codecs tiers, et les requêtes HTTPS boursières utilisent `curl` (Schannel) en repli automatique si OpenSSL 1.1 n'est pas présent.

---

## 2. Installation, compilation et lancement

### Cloner le dépôt
```bash
git clone https://github.com/urielhgb7-arch/cashflood.git
cd cashflood
```

### Sous Windows 64 bits (PowerShell + MinGW Qt 5.12.12)
```powershell
$env:PATH = "D:\Qt\5.12.12\mingw73_64\bin;D:\Qt\Tools\mingw730_64\bin;D:\Qt\Tools\CMake_64\bin;" + $env:PATH
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4

# Exécuter les tests automatiques
$env:QT_QPA_PLATFORM = "offscreen"
ctest --test-dir build --output-on-failure

# Lancer l'application
Start-Process ".\build\Cashflood.exe"
```

### Sous Windows 32 bits (PowerShell + MinGW 32 bits Qt 5.12.12)
```powershell
$env:PATH = "D:\Qt\5.12.12\mingw73_32\bin;D:\Qt\Tools\mingw730_32\bin;D:\Qt\Tools\CMake_64\bin;" + $env:PATH
cmake -S . -B build-win32 -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build-win32 -j 4

# Exécuter les tests automatiques
$env:QT_QPA_PLATFORM = "offscreen"
ctest --test-dir build-win32 --output-on-failure

# Lancer l'application
Start-Process ".\build-win32\Cashflood.exe"
```

### Sous Linux (GCC / CMake)
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
./build/Cashflood
```

### Avec Qt Creator
1. Ouvrir le fichier `CMakeLists.txt` à la racine du projet.
2. Sélectionner le kit **Desktop Qt 5.12.12 MinGW 64-bit** (ou 32-bit / GCC sous Linux).
3. Cliquer sur **Build** puis **Run**.

*(Pour distribuer l'exécutable Windows hors poste de développement, lancez `windeployqt build\Cashflood.exe` depuis le dossier `bin` de votre kit Qt.)*

---

## 3. Ce qu'il faut pour utiliser l'application

- **Stockage local automatique** : au premier démarrage, Ca$hfl00d crée automatiquement sa base SQLite locale (aucun serveur ni compte en ligne requis).
- **Jeu de démonstration intégré** : vous pouvez cliquer sur **Charger les données de démonstration** (depuis le tableau de bord ou `Outils -> Charger les données de démonstration`) pour explorer tous les écrans avec des comptes, opérations, budgets et dettes prêts à l'emploi.
- **Connexion Internet (optionnelle)** : l'application fonctionne à 100 % hors ligne pour vos finances ; Internet sert uniquement à récupérer les cours en direct (Yahoo Finance, BRVM RichBourse, Crypto) et les flux radio web (un jeu hors ligne `FileQuoteProvider` prend automatiquement le relais sans connexion).
- **Sécurité locale (optionnelle)** : un code **PIN** chiffré (SHA-256 salé) peut être activé via `Outils -> Verrouillage PIN local...`.

---

## 4. Comment utiliser Ca$hfl00d (guide rapide)

### Interface générale
- **Dock macOS (en bas)** : cliquez sur les icônes pour naviguer entre les 9 écrans principaux (`Accueil`, `Opérations`, `Comptes`, `Catégories`, `Budgets`, `Échéances`, `Dettes`, `Analyses`, `Bourse / Crypto`) et accéder en 1 clic aux 4 utilitaires à droite du séparateur (`Exports PDF / CSV`, `Simulateur`, `Lecteur Média`, `Palette Ctrl+K`).
- **Barre supérieure** :
  - **Recherche rapide (`Ctrl+K`)** : ouvre une palette visuelle filtrable (`Tout afficher`, `Écrans`, `Marchés & Crypto`, `Actions rapides`) et permet la saisie express d'opération (ex. tapez `-4500 transport` ou `+150000 salaire` puis appuyez sur `Entrée`).
  - **Solde consolidé & Mode Discret (`Ctrl+H`)** : l'icône œil floute ou affiche les montants sensibles.
  - **`+ Ajouter`** : ouvre la modale de nouvelle transaction avec bascule Dépense/Revenu, calendrier complet et sélection rapide d'étiquettes.
  - **Menu `Outils`** : regroupe simulateur, exports, étiquettes, échéances, verrouillage PIN, démonstration, réinitialisation, paramètres, consignes (`F1`) et fermeture.
  - **Bouton Lune / Soleil (`Ctrl+T`)** : bascule entre le thème clair et le thème sombre avec transition radiale.

### Utiliser le calendrier avancé (`RichDateEdit`)
Cliquez sur n'importe quel champ date pour ouvrir le sélecteur complet :
- **Année** : naviguez avec `<` et `>`.
- **Mois** : cliquez directement sur `Jan` à `Déc` (dans les champs au format `MM/yyyy`, le clic sur un mois valide et ferme automatiquement).
- **Semaine ISO (`S01`..`S53`)** : cliquez sur un badge `Sxx` dans la colonne de gauche pour sélectionner la semaine complète (du lundi au dimanche).
- **Jour & Validation** : cliquez sur un chiffre pour choisir le jour, utilisez `Aujourd'hui` / `1er mois` / `Fin mois`, ou cliquez sur `Valider`.

### Créer des règles automatiques par Glisser-Déposer
Dans l'écran **Catégories** :
1. Choisissez un mot-clé dans la liste de gauche (ou saisissez-en un nouveau dans le champ dédié).
2. Maintenez le clic et **glissez-déposez** le mot-clé sur la catégorie cible au centre.
3. Toutes les futures opérations contenant ce mot-clé seront automatiquement rangées dans cette catégorie.

### Exporter un rapport PDF, CSV ou JSON
Cliquez sur l'icône **Exports PDF / CSV** dans le Dock inférieur (ou `Outils -> Centre d'exports...`) :
1. Sélectionnez la date de **Début** et la date de **Fin** (vous pouvez aussi cliquer une semaine `Sxx` dans `Début` pour remplir automatiquement du lundi au dimanche).
2. Choisissez **Tous les comptes** ou un compte précis dans la liste déroulante.
3. Cliquez sur :
   - **`Générer PDF...`** pour obtenir un rapport A4 vectoriel (Logo, 3 cartes KPI, répartition par catégorie et barres de progression des budgets).
   - **`Exporter CSV...`** pour exporter toutes les opérations ou uniquement la plage/compte choisi.
   - **`Exporter JSON...`** pour sauvegarder l'intégralité de la base.

### Raccourcis clavier
| Raccourci | Action |
|---|---|
| `Ctrl+K` | Ouvrir la recherche visuelle & saisie express |
| `Ctrl+H` | Activer / désactiver le Mode Discret |
| `Ctrl+T` | Basculer entre le thème Clair et Sombre |
| `F1` | Afficher le mémo des fonctionnalités et raccourcis |
| `Échap` | Fermer la fenêtre modale / palette active |

---

## 5. Ensemble des fonctionnalités

### Socle obligatoire (F1 à F6)
| ID | Fonctionnalité | Ce qu'elle permet |
|---|---|---|
| **F1** | **Transactions** | Créer, modifier, supprimer, catégoriser et étiqueter des dépenses/revenus ; suppression sécurisée avec infobulles précises. |
| **F2** | **Comptes** | Créer, modifier, réorganiser et supprimer des comptes (Courant, Mobile Money, Épargne, Cash) avec calcul du solde réel. |
| **F3** | **Catégories** | Gérer les catégories colorées et configurer des règles automatiques par glisser-déposer. |
| **F4** | **Budgets** | Fixer des plafonds mensuels par catégorie, suivre la consommation en direct et recevoir des alertes visuelles/PC (`>= 85 %` ou dépassé). |
| **F5** | **Recherche & Filtres** | Filtrer par texte, plage de dates, semaine, compte, catégorie, type, montant min/max et étiquette. |
| **F6** | **Réinitialisation** | Remettre à zéro toutes les données via l'entrée rouge dans `Outils ▼`, la section **Zone de danger** (`Paramètres...` regroupant toutes les actions destructrices) ou `Ctrl+K`, avec confirmation explicite. |

### Fonctionnalités avancées & Bonus
- **Tableau de bord analytique** : Solde net, **Reste à vivre quotidien** (Safe-to-Spend), **Score de santé financière (/100)** et **Heatmap d'activité type GitHub (53x7)**.
- **Tirelires actives** : Suivi d'objectifs d'épargne depuis l'écran `Budgets`.
- **Échéances & Radar d'abonnements** : Planification des charges fixes, calcul du coût annuel et génération automatique à échéance.
- **Dettes & Optimiseur** : Suivi des dettes/créances, paiements partiels impactant les comptes et classement automatique (Boule de neige vs Échéance urgente).
- **Analyses & Projections** : Graphiques multi-vues, **Diagramme de flux Sankey** (revenus vers catégories/épargne) et simulateur d'**indépendance financière (FIRE)**.
- **Bourse, BRVM & Pôle Crypto** : Cours réels Yahoo Finance et BRVM (`RichBourse`), ruban boursier défilant en continu façon broker (60 fps), mode Courbe/Aire ou Bougies (`QCandlestickSeries`) sur 8 horizons avec graduations complètes, mise à jour progressive toutes les **2 s** sans chevauchement réseau, tableaux fluides (`ScrollPerPixel`), convertisseur multi-devises (`XOF`, `EUR`, `USD`, `GBP`) et alertes de seuil.
- **Simulateur Trading, Paiement & Crédit** : Portefeuille virtuel (1 000 000 XOF), ordres d'achat/vente aux cours live et calcul d'échéancier de crédit ou placement à intérêts composés sans toucher aux comptes réels.
- **Lecteur Audio / Vidéo & Radio Web** : File d'attente multi-fichiers, glisser-déposer de médias locaux, contrôles `-10 s / +10 s`, vitesse `0.5x..2x`, mode fenêtre vidéo flottante détachable sur tout l'écran (PiP) et gestionnaire de relais radio.
- **Portabilité & Rapports** : Import/Export CSV (UTF-8 `;`) et JSON avec rapport de validation ligne par ligne, plus export PDF vectoriel par plage et par compte.

---

## 6. Structure du projet

```text
cashflood/
├── CMakeLists.txt
├── README.md, CONTRIBUTING.md
├── src/
│   ├── main.cpp            Point d'entrée, initialisation AppContext et écran PIN
│   ├── models/             Entités typées (Account, Category, Transaction, Budget, Debt...)
│   ├── db/                 DatabaseManager, migrations SQLite et dépôts (*Repository)
│   ├── services/           Logique métier (AppContext, ReportService, StockService...)
│   ├── qtmodels/           Modèles Qt pour tableaux et listes
│   ├── views/              Écrans Qt Widgets, Dock macOS, RichDateEdit, Simulateur, Médias
│   └── utils/              Formateurs de montants et ressources applicatives
├── resources/              Thèmes QSS clair/sombre, polices TTF, icônes, SQL, cotations de repli
├── tests/                  Suites CTest (tst_database, tst_models, tst_qtmodels, tst_services, tst_smoke)
└── docs/                   JOURNAL.md, cahier des charges, architecture et diagrammes
```

Architecture en couches strictes : **Vues -> Services -> Dépôts (`src/db/`) -> SQLite**. Aucune vue n'exécute de SQL direct.
