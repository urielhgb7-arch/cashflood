# Ca$hfl00d

Application de bureau de **gestion financière personnelle** en C++/Qt avec base de données SQLite intégrée.
Épreuve pratique Qt 2026-2027 — **Groupe 08** .

> Avant de coder : lis [`CONTRIBUTING.md`](CONTRIBUTING.md). Il décrit comment on travaille (branches, commits, PR, preuves de compilation).

---

## Fonctionnalités

**Socle obligatoire** (objectif : fonctionnel le **25 nov**)

| ID | Fonctionnalité |
|---|---|
| F1 | Transactions : créer, modifier, supprimer, catégoriser |
| F2 | Comptes : créer, modifier, réorganiser, supprimer |
| F3 | Catégories |
| F4 | Budgets : plafonds par catégorie et suivi |
| F5 | Recherche et filtrage des transactions |
| F6 | Réinitialisation des données |

**Bonus** (du 26 nov au 2 déc, par ordre de priorité) : thème clair/sombre, graphiques, import/export CSV/JSON, étiquettes et catégories colorées, transactions récurrentes, rapport PDF, bourse (en dernier).

---

## Organisation de l'équipe

> **Proposition de départ, à discuter ensemble lors de la première réunion.** Les rôles ci-dessous sont des suggestions fondées sur les besoins du projet ; ils ne sont attribués à personne pour l'instant. Chacun peut proposer de changer ou d'échanger, et on ajuste selon les envies et les points forts de chacun.

| Rôle | Responsabilités |
|---|---|
| **Responsable** | Architecture, schéma SQL et `DatabaseManager`, diagramme de classes, gestion des droits et des réglages GitHub, relecture des PR qui touchent au schéma ou à la structure, intégration dans `main`, décision de livraison, tags |
| **Transactions** | Vue et modèle des transactions (F1), recherche et filtres (F5) |
| **Comptes et budgets** | Comptes (F2), catégories (F3), budgets (F4) |
| **Bonus, qualité et documentation** | Thème, graphiques, import/export, tests, manuel, rapport |

Chacun écrit aussi sa partie du rapport et relit les PR des autres.

**Temps de travail prévu** : 5 h par personne par jour cette semaine , puis 2 h par jour les semaines suivantes.

---

## Environnement (identique pour tous)

| Élément | Valeur |
|---|---|
| Qt | **5.12.12** (doit correspondre à `QT_VERSION` dans `.github/workflows/ci.yml`) |
| Compilateur | Kit Qt 5.12.12 : MinGW 7.3.0 64 bits |
| Système de build | **CMake** (recommandé) |
| Base de données | SQLite via `QtSql` |
| IDE | Qt Creator |

### Compiler et lancer

Avec Qt Creator : ouvrir `CMakeLists.txt`, choisir le kit de la version de Qt ci-dessus, puis *Build → Run*.

En ligne de commande :

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Si ça ne marche pas au bout de 15 minutes : message `[Projet]` dans le groupe.

---

## Structure du projet

```
Cashflood/
├── CMakeLists.txt
├── README.md · CONTRIBUTING.md
├── src/
│   ├── main.cpp
│   ├── models/      Entités : Account, Category, Transaction, Budget…
│   ├── dao/         Accès SQLite (le seul endroit où il y a du SQL)
│   ├── services/    Logique métier : BudgetService, BalanceService…
│   ├── qtmodels/    Modèles Qt pour les vues (QAbstractTableModel, proxies)
│   ├── views/       Fenêtres et widgets
│   └── utils/
├── resources/       Icônes, thèmes (.qss), scripts SQL (sql/), données de démonstration
├── tests/
└── docs/            Cahier des charges, UML, rapport, manuel, JOURNAL.md
```

Architecture en couches : **vues → services → DAO → SQLite**. Les vues ne contiennent pas de SQL.

---

## Conventions

- **Branches** : `prénom/ce-que-tu-fais`
- **Commits** : Conventional Commits, type et scope en anglais, description en français
- **Scopes** : `db`, `dao`, `models`, `services`, `views`, `transactions`, `accounts`, `categories`, `budgets`, `search`, `theme`, `charts`, `import-export`, `recurring`, `docs`, `ci`, `build`
- **Code** : noms en anglais, commentaires en français, chaque fonction publique documentée
- **Fusion** : *Squash and merge*, après CI verte, relecture et test par un autre membre

---

## Planning

| Jalon | Date | Objectif |
|---|---|---|
| Socle | **25 nov** | F1 à F6 fonctionnels, compilation validée |
| Bonus | **2 déc** | Fonctionnalités additionnelles |
| Stabilisation | 3 → 7 déc | Corrections, rapport, UML, manuel. **Gel du code le 7 déc** |
| Livraison | **8 déc, 23h59** | Test final sur les 4 machines, archive prête |
| Marge | 9 → 11 déc | Réserve ; rendu officiel le **11 déc à 23h59** |

Le diagramme de classes et le schéma de la base sont faits **en premier** (`docs/`), puis ajustés en codant.

---

## Test final de compilation (8 déc)

Chaque membre décompresse l'archive dans un dossier vide, compile, lance l'application et parcourt les fonctionnalités F1 à F6 et les bonus.

| Membre | OS | Qt / compilateur | Compile | Lance | Fonctions OK | Date |
|---|---|---|---|---|---|---|
| Membre 1 | | | ☐ | ☐ | ☐ | |
| Membre 2 | | | ☐ | ☐ | ☐ | |
| Membre 3 | | | ☐ | ☐ | ☐ | |
| Membre 4 | | | ☐ | ☐ | ☐ | |

**On ne livre pas tant que les 4 lignes ne sont pas cochées.**

---

## Livrables

- [ ] Archive `Groupe_08.zip` : un seul envoi par équipe, sans exécutables
- [ ] Rapport : membres, fonctionnalités implémentées, architecture en UML, manuel d'utilisation
- [ ] Projet Qt Creator complet, avec jeu de données de démonstration
- [ ] Compilation vérifiée sur les 4 machines

Génération de l'archive :

```bash
git archive --format=zip --prefix=Groupe_08/ -o Groupe_08.zip main
```
