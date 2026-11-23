# Journal des décisions techniques — Ca$hfl00d (Groupe 08)

Chaque ligne consigne une décision technique importante et sa justification afin d'alimenter le rapport final.

| Date | Tâche | Décision | Pourquoi |
|---|---|---|---|
| 2026-11-22 | Socle (`a1`) | Compilation de `resources.qrc` via `qt5_add_resources` dans une bibliothèque statique `cashflood_core` séparée de l'exécutable `Cashflood` | Permet d'exécuter tous les tests `ctest` sur le cœur sans dépendre des fenêtres Qt Widgets et évite le bug d'échappement du caractère `$` de `CMAKE_AUTORCC`. |
| 2026-11-22 | CI (`a1`) | Utilisation de l'architecture `win64_msvc2017_64` pour Qt 5.12.12 sous Windows dans GitHub Actions | Les binaires officiels Qt 5.12.12 n'existent qu'en `msvc2017_64` (compatible ABI avec MSVC 2019/2022) ; `win64_msvc2019_64` n'apparaît qu'avec Qt 5.15. |
| 2026-11-23 | Modèles (`a2`) | Utilisation d'énumérations fortement typées (`enum class AccountType`, `CategoryKind`, `TransactionKind`) avec conversion explicite `toString` / `xFromString(..., bool *ok)` et `id = 0` par défaut | Garantit la cohérence avec les contraintes `CHECK` de SQLite tout en détectant explicitement les valeurs inconnues sans exception ni couplage SQL dans `src/models/`. |
| 2026-11-23 | Base & Migrations (`a3`–`a11`) | Migrations SQLite pilotées par `PRAGMA user_version` (`001_init.sql` v1 puis `002_extensions.sql` v2) et connexions Qt nommées par UUID dans `DatabaseManager` | Rend `createSchema()` idempotent, préserve `settings` lors de `resetAll()` et isole totalement chaque test unitaire `:memory:`. |
| 2026-11-23 | Services & Vues (`F1`–`F6`, `B1`–`B7`) | Racine de composition unique `AppContext`, repli hors ligne `FileQuoteProvider` pour `StockService`, export PDF natif `QPdfWriter` + `QTextDocument`, option `/utf-8` sous MSVC | Zéro SQL dans les vues, application 100 % utilisable hors ligne, aucune dépendance externe hors Qt 5.12 et accents français préservés sous Windows MSVC. |
