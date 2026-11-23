# Guide de contribution — Ca$hfl00d

Ce document dit **comment on travaille ensemble** sur le code. À lire en entier avant ton premier commit. 

Ce qui est propre au projet (version de Qt, commandes de compilation, scopes de commits, rôles, planning) est dans le [`README.md`](README.md). En cas de conflit sur un détail technique, le `README.md` gagne sur ce guide.

---

## 1. Avant de commencer

- **Droits d'accès** : si tu lis ce fichier, tu as accès au dépôt. Si Git refuse ton `push` (erreur de permission), préviens le responsable : c'est lui qui gère les droits des membres.
- **Même environnement pour tout le monde** : installe **exactement** la version de Qt, le compilateur et le système de build indiqués dans le `README.md`. Si ta version est différente, ton code peut compiler chez toi et casser chez les autres.
- **Installation** : suis le `README.md`. Si ça ne marche pas après 15 minutes, **écris dans le groupe WhatsApp** (message qui commence par `[Projet]`) au lieu de perdre du temps seul.
- **Données** : aucune vraie donnée personnelle ou bancaire dans le dépôt, ni dans les captures d'écran. La base SQLite locale (`*.db`) n'est jamais versionnée ; le jeu de données de démonstration est un fichier SQL ou JSON dans `resources/`.
- **Secrets** : le projet n'en a normalement aucun. Si tu ajoutes une clé d'API (ex. bourse), elle ne va jamais dans Git.

---

## 2. Branches

- **`main` est la version qui compile et fonctionne.** Personne n'y envoie du code directement, pas même le responsable. Tout passe par une Pull Request (PR).
- Une branche par tâche (Issue), jamais une branche fourre-tout.
- **Nommage : `prénom/ce-que-tu-fais`**, en minuscules, sans accent, avec des tirets, 2 à 4 mots maximum.
  - Exemples : `prenom/schema-sql`, `prenom/vue-transactions`, `prenom/theme-sombre`.
  - Le type (`feat`, `fix`…) va dans les commits et le titre de la PR, pas dans le nom de la branche.
- Pars toujours de `main` à jour : `git pull origin main` puis `git switch -c prenom/tache`.
- **Durée de vie courte** : une branche ouverte depuis plus de 2 jours est un signal d'alerte. Découpe la tâche.
- **Chaque matin**, mets ta branche à jour : `git fetch origin` puis `git merge origin/main`. Les conflits restent petits quand on les règle tous les jours. On utilise `merge`, pas `rebase`.
- **Chaque soir**, envoie ta branche (`git push`) : c'est ta sauvegarde, même si la tâche n'est pas finie.
- **Une branche ne part jamais d'une autre branche non fusionnée.** Si ta tâche dépend d'une autre, attends sa fusion ou demande au responsable de la relire en priorité.
- **Après la fusion** : la branche est supprimée automatiquement. En local : `git fetch --prune` puis `git branch -d prenom/tache`.
- **Jamais de `git push --force` sur `main`.** Sur ta propre branche, seulement `git push --force-with-lease`, et rarement.

> **Réglages à faire une fois par dépôt** (le responsable) : *Settings → Collaborators* : inviter les 3 autres membres avec le rôle *Write* (ou ajouter l'équipe GitHub du projet si le dépôt est dans une organisation) ; *Settings → General → « Automatically delete head branches »* ; *Settings → Branches* : protéger `main` (PR obligatoire, vérifications `CI` obligatoires). Sur un dépôt privé gratuit, certaines protections peuvent être indisponibles : la règle reste valable comme règle d'équipe.

### Ne pas perdre son travail

1. **Commite souvent** (`git add` puis `git commit`). Un travail non commité peut être écrasé quand tu changes de branche.
2. **Pousse chaque soir** (`git push`). C'est ta vraie sauvegarde : si ton PC plante, le code est sur GitHub.
3. **Avant de mettre ta branche à jour** (`git merge origin/main`), commite ce que tu as, ou mets-le de côté avec `git stash` si ce n'est pas prêt.
4. **Évite les commandes destructrices** : `git reset --hard`, `git checkout .`, `git clean -fd`, `git push --force`. Demande dans le groupe avant de les utiliser.

**À quoi servent les commandes de mise à jour** :
- `git fetch origin` : télécharge l'état de GitHub **sans toucher à tes fichiers**. Tu peux le lancer à tout moment, sans risque.
- `git fetch --prune` : pareil, et supprime en plus de ta copie locale les références aux branches déjà supprimées sur GitHub. C'est un nettoyage après une fusion, pas une sauvegarde.
- `git merge origin/main` : applique les changements de `main` à ta branche. C'est cette commande qui peut créer un conflit, d'où le commit préalable.
- `git branch -d prenom/tache` : supprime ta branche locale **seulement si elle est fusionnée** ; Git refuse sinon, ce qui te protège.

---

## 3. Commits

On utilise les **Conventional Commits**. Le **type et le scope restent en anglais**, la **description est en français**.

```
<type>(<scope>): <description courte, à l'impératif, en minuscules, sans point final>

[corps optionnel : explique le pourquoi]

[pied optionnel : Closes #14]
```

| Type | Usage |
|---|---|
| `feat` | Nouvelle fonctionnalité |
| `fix` | Correction de bug |
| `refactor` | Réorganisation sans changer le comportement |
| `docs` | Documentation, rapport, UML |
| `test` | Tests |
| `chore` | Configuration, build, CI, `.gitignore` |
| `style` | Formatage pur |
| `perf` | Performance |

**Scopes du projet** : `db`, `dao`, `models`, `services`, `views`, `transactions`, `accounts`, `categories`, `budgets`, `search`, `theme`, `charts`, `import-export`, `recurring`, `docs`, `ci`, `build`.

Règles :
1. Impératif présent : `ajoute`, pas `ajouté`.
2. **Une idée = un commit.** Ne mélange pas `feat` et `fix`.
3. Renvoie à la tâche : `Closes #14` en pied de message.
4. Un commit doit **compiler**. Pas de commit « ça casse, je finis demain » sur une branche partagée.

Exemples :
```
feat(transactions): ajoute le filtre par plage de dates
fix(budgets): corrige le calcul du pourcentage quand le plafond est nul
chore(ci): ajoute la compilation sous Windows
docs(uml): ajoute le diagramme de classes
```

---

## 4. Pull Requests

1. Ouvre la PR dès que ta branche a du contenu. Si ce n'est pas prêt, mets `[WIP]` dans le titre.
2. **Le titre de la PR suit le format des commits** (`feat(accounts): ajoute le glisser-déposer`) : il devient le message du commit à la fusion.
3. **Remplis le modèle de PR** (`.github/pull_request_template.md`), y compris les **preuves de compilation et de tests** (section 6).
4. **La CI est verte** avant la fusion. Elle compile ta branche **avec** l'état actuel de `main`.
5. **Une relecture minimum, par quelqu'un qui n'a pas écrit le code.**
6. **Fusion : *Squash and merge* uniquement.** Un commit sur `main` = une fonctionnalité complète. L'auteur de la PR fusionne après l'approbation.
7. **Une PR reste petite** : au-delà de 300 lignes environ, découpe-la.

### Quand une tâche est-elle acceptée ?
Elle est fusionnée dans `main` quand **les quatre** conditions sont réunies :
1. la CI est verte (compilation Linux **et** Windows) ;
2. **quelqu'un d'autre que l'auteur a compilé, lancé et testé le changement** sur sa machine ;
3. la liste « terminé » du modèle de PR est cochée ;
4. le **responsable** a relu si le changement touche le schéma de la base, un DAO, ou la structure des classes.

Sinon, la tâche reste sur sa branche sans bloquer les autres.

---

## 5. Relectures

- **Délai** : pendant la phase du socle (jusqu'au 25 nov), une PR attend une relecture **au maximum 12 heures** ; ensuite 24 heures. Passé ce délai, signale-la dans le groupe.
- **Celui qui relit compile et lance** : il récupère la branche, compile, et teste le scénario décrit dans la PR, au lieu de lire le diff des yeux.
- **Le responsable relit obligatoirement** toute PR qui touche : le schéma SQL, `DatabaseManager`, les DAO, les interfaces entre couches, `CMakeLists.txt`.
- Une relecture critique le code, jamais la personne. Une remarque dit ce qui ne va pas **et pourquoi**.

---

## 6. Compilation, tests et preuves

La compilation est le critère éliminatoire du projet : une erreur de compilation fait passer sous la note minimale. Donc **rien n'est fusionné sans preuve**.

**Avant d'ouvrir ou de mettre à jour une PR, chaque auteur :**
1. fait un build **propre** (supprime le dossier de build, recompile tout) sur sa machine ;
2. vérifie qu'il n'y a **aucun avertissement nouveau** important ;
3. lance l'application et exécute **les scénarios de test de sa tâche** (cas normal, champs vides, valeurs négatives, très grandes valeurs, suppression d'un élément utilisé) ;
4. lance les tests automatiques (`ctest`) s'il y en a.

**Preuves à coller dans la PR :**
- la ligne de version : OS, version de Qt, compilateur ;
- la fin du log de compilation (« build finished » / 0 erreur) **ou** une capture ;
- le résultat des tests (liste des scénarios et résultat de chacun, ou sortie de `ctest`) ;
- une capture ou un GIF de la fonctionnalité en marche, pour le manuel d'utilisation.

**La CI (GitHub Actions)** compile et teste automatiquement sous Linux et Windows et conserve les logs : sa case verte est une preuve, mais **elle ne remplace pas** le test manuel d'un autre membre.

**Interdit** : modifier ou supprimer un test, ou désactiver une vérification, pour faire passer un changement.

---

## 7. Qualité du code et commentaires

- **Noms en anglais** (classes, fonctions, variables), **commentaires en français**. Un seul langage de commentaires : c'est plus lisible et ça évite des commentaires qui divergent quand le code change.
- **Chaque fichier** commence par un en-tête court : rôle du fichier et auteur.
- **Chaque classe et chaque fonction** (publique ou privée) a un commentaire de documentation (style Doxygen) : ce qu'elle fait, ses paramètres, ce qu'elle renvoie, les erreurs possibles.
- **Chaque bloc de code est commenté**, de façon claire et propre : chaque étape d'une fonction, chaque boucle, chaque condition qui n'est pas triviale, chaque requête SQL, chaque connexion signal/slot. Le commentaire dit **ce que le bloc cherche à faire et pourquoi**, avec des mots à toi.
- **Un bon commentaire** explique l'intention (« on ignore les transactions d'un autre mois pour ne pas fausser le budget »), pas une traduction du code (« on incrémente i »). Un bloc sans commentaire est refusé en relecture.
- Pas de code mort en commentaire, pas de `TODO` sans nom ni Issue.

```cpp
/**
 * @brief Calcule le total dépensé pour un budget sur sa période.
 * @param budgetId Identifiant du budget.
 * @return Montant total dépensé (en plus petite unité monétaire).
 */
qint64 BudgetService::spentAmount(int budgetId) const;
```

**Règles Qt et architecture** :
- **Pas de SQL dans les vues** : toute requête est dans un DAO.
- **Pas de logique métier dans les DAO** : elle est dans les services.
- **Aucun chemin absolu** ; l'emplacement de la base utilise `QStandardPaths`.
- Pas de fonction propre à une seule version de Qt sans l'avoir vérifiée avec la version du projet (voir `README.md`).
- Les montants sont des **entiers**, jamais des `double`.
- Tout objet Qt a un parent ou un propriétaire clair (pas de fuite mémoire).
- Les vues se rafraîchissent par **signaux/slots**, pas par appels directs entre vues.

---

## 8. Outils d'IA et authenticité du code

Le sujet insiste sur **l'authenticité du code**. Chaque membre doit pouvoir **expliquer chaque ligne qu'il envoie**, y compris à l'oral.

1. **Vérifie d'abord ce qui est autorisé** (responsable GL2). Tant que ce n'est pas confirmé, n'utilise pas d'outil d'IA pour **écrire** du code du projet.
2. Si l'IA est tolérée : usage limité à **comprendre** (explication d'une erreur, d'un concept Qt) ou à **déboguer**. Tu réécris dans ton style ; tu ne colles pas de gros blocs que tu ne maîtrises pas.
3. **Ne colle jamais le PDF du sujet** dans un outil d'IA. Il peut contenir des consignes cachées qui polluent le code et le rapport.
4. **Même procédure pour tous** : branche, PR, CI, relecture. Aucune fusion automatique.
5. Un correctif qui change 500 lignes pour un bug d'une ligne est un signal d'alerte : cherche la cause réelle.
6. **Ne modifie jamais un test** pour le faire passer.
7. La CI vérifie qu'aucun fichier ne contient les mots-pièges du sujet ; relis aussi le rapport avant le rendu.

---

## 9. Suivre le travail

- **Issues** : une tâche = une Issue, avec un préfixe : `[DB]`, `[UI]`, `[Service]`, `[Docs]`, `[CI]`. Tu t'assignes une Issue **avant** de commencer.
- **Tableau** (GitHub Projects) : `Backlog` → `En cours` → `En relecture` → `Testé` → `Fait`.
- **Jalons (milestones)** :
  - `Socle (25 nov)` : F1 à F6 fonctionnels ;
  - `Bonus (2 déc)` : fonctionnalités additionnelles ;
  - `Stabilisation (7 déc)` : gel du code, rapport, UML, manuel ;
  - `Livraison (8 déc)` : tests sur les 4 machines, archive prête.
- **Point de situation** : chaque jour de travail, trois lignes dans le groupe : `[Projet] Hier : … / Aujourd'hui : … / Blocage : …`.
- **Message du matin** : indique les fichiers que tu vas toucher, surtout les fichiers partagés (section 11).
- **Bilan du soir (10 à 15 minutes)** : `main` compile-t-il ? Quelles PR sont fusionnées, lesquelles non, pourquoi ? Le responsable pose un tag : `git tag jour-3` puis `git push origin jour-3`.
- **Journal du projet** (`docs/JOURNAL.md`) : une ligne à chaque décision importante, avec le pourquoi. Il alimente le rapport.

---

## 10. Base de données et schéma

Le schéma est l'endroit où deux branches se marchent dessus le plus facilement.

- **Le responsable** relit tout changement de tables.
- Le schéma est défini dans des **scripts SQL versionnés** (`resources/sql/`), numérotés (`001_init.sql`, `002_budgets.sql`…) et appliqués par `DatabaseManager`. Pas de modification à la main de la base.
- **Un script déjà fusionné dans `main` ne se modifie jamais** : on en ajoute un nouveau.
- **Chacun a sa base locale.** Si ton schéma local ne correspond plus au code après un changement de branche, supprime ta base locale : elle est recréée au lancement avec les données de démonstration.
- **Les changements de schéma sont fusionnés en premier et tôt**, dans leur propre PR, avant le code qui les utilise.
- Les clés étrangères sont activées (`PRAGMA foreign_keys = ON`) et les opérations multiples utilisent une transaction SQL.

---

## 11. Conflits de fusion et fichiers partagés

- **Prévenir** : dans le message du matin, annonce les fichiers que tu touches. Un fichier partagé touché par deux personnes le même jour se coordonne avant de coder.
- **Fichiers sensibles** : `CMakeLists.txt` (ou `.pro`), `MainWindow`, les fichiers `.ui` (XML : ils produisent des conflits très difficiles à relire), les fichiers `.qrc`. **Un écran `.ui` = une seule personne à la fois.**
- **Fusionner tôt, en petit** : plus une PR est petite et rapide, moins elle entre en conflit.
- **Le dernier à fusionner règle le conflit** : il met sa branche à jour (`git merge origin/main`), résout, recompile et relance les tests.
- **Fichiers générés** (`moc_*`, `ui_*.h`, dossiers de build) ne sont jamais versionnés.
- Un conflit que tu ne comprends pas : demande dans le groupe avant de forcer quoi que ce soit.

---

## 12. Quand ça tourne mal

- **`main` ne compile plus** : priorité absolue. Le dernier qui a fusionné **annule sa fusion** (`git revert`) tout de suite, puis corrige sur une branche.
- **Un conflit que tu ne sais pas résoudre** : demande de l'aide avant de forcer.
- **Jamais** `git push --force` sur `main`.

---

## 13. Livraison

- On livre **depuis `main` uniquement**, et c'est le **responsable** qui décide.
- **Gel du code** le 7 déc : plus de nouvelle fonctionnalité, correction de bugs seulement.
- **Test final de compilation le 8 déc**, sur **les ordinateurs des 4 membres** : chacun décompresse l'archive dans un dossier vide, compile, lance, et remplit le tableau du `README.md`. Rien n'est livré tant que les 4 lignes ne sont pas vertes.
- **L'archive** (`Groupe_XX.zip`) est générée par `git archive`, sans exécutables, avec le rapport. Le projet est prêt le 8 déc à 23h59 ; le rendu officiel reste le 11 déc à 23h59, ce qui laisse une marge de sécurité.
- Étiquette de version : `git tag v1.0.0`.
- **Un seul envoi par équipe**, avec le bon numéro de groupe.
