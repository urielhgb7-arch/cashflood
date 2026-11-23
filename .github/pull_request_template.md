## Ce que fait cette PR
Closes #

## Comment je l'ai testée
<!-- Liste les scénarios et le résultat de chacun : cas normal, champs vides, valeurs négatives, très grandes valeurs, suppression d'un élément utilisé… -->

## Preuve de compilation
- OS / version de Qt / compilateur :
- Build propre fait (dossier de build supprimé puis recompilé) : ☐
- Fin du log de compilation ou capture (0 erreur) :

```
(colle ici la fin du log)
```

## Preuve des tests
<!-- Sortie de ctest, ou tableau des scénarios manuels. Colle aussi une capture ou un GIF de la fonctionnalité en marche (utile pour le manuel). -->

## Le relecteur doit regarder en premier

## Liste « terminé »
- [ ] Je comprends chaque ligne que j'envoie et je peux l'expliquer
- [ ] Le titre de la PR suit le format `type(scope): description`
- [ ] La CI est verte (Linux et Windows)
- [ ] Les commentaires sont en français, les fonctions publiques sont documentées
- [ ] Pas de SQL dans les vues, pas de chemin absolu, montants en entiers
- [ ] Aucun fichier inutile (build, `*.pro.user`, `*.db`, exécutables, captures hors de `docs/`)
- [ ] Si le schéma de la base change : nouveau script SQL numéroté, aucun script déjà fusionné modifié
- [ ] Testée, compilée et lancée par un autre membre que l'auteur
- [ ] Relecture d'Uriel demandée si : schéma SQL, DAO, `DatabaseManager`, `CMakeLists.txt`, interfaces entre couches
- [ ] `docs/JOURNAL.md` mis à jour si la décision est importante
