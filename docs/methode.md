# Méthode de travail

## Principe

On construit le modèle par étapes (route, puis anneau, entrées et sorties, deuxième voie,
piétons). Chaque étape suit le même cycle. Le rapport avance avec le code, pas après.

## Cycle d'une étape

1. **Question.** Ce que l'étape doit permettre, en une phrase (dans `ETAT.md`).
2. **Hypothèses.** Hypothèses nouvelles `H-xx` dans `docs/hypotheses.md`, avec leur
   origine : observation physique, source, ou simplification assumée.
3. **Décisions.** Tout choix entre plusieurs options passe par `journal.md` :
   options, conséquences sur le modèle, conséquences côté SE, choix de Vianney.
4. **Règles et propriétés.** Règles écrites à partir des hypothèses ; propriétés qui en
   découlent énoncées et démontrées (sinon : conjecture).
5. **Traduction SE.** Ressource, accès concurrent, synchronisation, problème classique
   (`docs/correspondance-se.md`).
6. **Critère de validation.** Écrit dans `docs/validation.md` avant de coder.
7. **Code.** Une tâche courte décrite dans un fichier `Tache_xx_*.md` de la phase,
   mise à jour de `SPEC.md` (avec accord).
8. **Exécution et figure.** Lancer, produire la figure par script, comparer au critère.
9. **Rapport.** Section correspondante complétée.
10. **Clôture.** `ETAT.md`, entrée de journal, commit par Vianney, ou par Claude sur son ordre.

Une étape non terminée reste « en cours » dans `ETAT.md`, avec ce qui manque.

## Commits

Un commit par intention cohérente, build vérifié. Ne pas ajouter `build/`, `*.o`, `sim`, `sim_proc`, `obs_dump`, `visu/visu`.
Ajouter les fichiers un par un plutôt que `git add .`.

```
préfixe : résumé court

Pourquoi :
- ...

Ce qui change :
- fichier : ...

Vérification :
- make clean && make : OK
- ./sim : sortie attendue

Limites / suites :
- ...
```

Préfixes : `tâche N :`, `modèle :`, `rapport :`, `docs :`, `build :`, `config :`.

## Reprendre seul

1. Lire `ETAT.md`.
2. Lire les décisions « en vigueur » de `journal.md` et `SPEC.md`.
3. `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check`,
   `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check MODE=verifs`,
   `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check MODE=debug`,
   puis `make -C rapport`.
4. Reprendre à la prochaine action.
