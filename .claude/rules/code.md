---
paths:
  - "phase*/**"
  - "outils/**"
---

# Règles pour le code

## Construction et vérification

- C11 : `-Wall -Wextra -Werror -pedantic -std=c11` (voir le `makefile` de la phase).
- Après chaque tâche, la régression complète dans les trois modes, sorties montrées :
  - `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check`
  - `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check MODE=verifs`
  - `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check MODE=debug`
- Quand `visu/` est touché, vérifier aussi `make -C phase1_Route_et_Vehicules visu`.
- Ne jamais laisser un build cassé.

## Style

- Identifiants en anglais (`Vehicle`, `step_accelerate`), commentaires et textes en
  français.
- Commentaires courts : le pourquoi, ou le renvoi à la décision (`/* D4 étape 1, D6 */`).
  Pas de paraphrase du code, pas de bandeaux décoratifs, pas d'emoji.
- Paramètres (`ROAD_LENGTH`, `V_MAX`, longueur, probabilités, graine) à un seul endroit.
  Valeur provisoire marquée comme telle.
- Préconditions et invariants par `assert` (`0 ≤ v ≤ V_MAX`, position dans la route,
  pas deux véhicules dans une cellule). Pas de retour silencieux ni de correction
  silencieuse de borne.
- Séparer l'état, la règle de mise à jour et l'affichage. Le modèle ne dépend jamais
  de l'affichage.
- Pas de bibliothèque externe sans accord.
- Aucun en-tête de bibliothèque graphique hors de `visu/`. `sim`, `sim_proc`, `obs_dump`, `make`, `make test` et `make check` ne dépendent d'aucune bibliothèque graphique (D33).
- Le processus « simulation » reste à un seul thread et ne charge aucune bibliothèque graphique : il fait `fork` à chaque entrée, et après un `fork` dans un programme à plusieurs threads le fils ne peut appeler que des fonctions sûres vis-à-vis des signaux jusqu'à `execve` (`man 2 fork`, DESCRIPTION). L'affichage est lancé par `fork` + `exec` (D33).
- Toute donnée affichée passe par l'observation (`observ.h`) ; `visu` ne lit jamais l'état interne de la simulation (D34, D35). Toute structure écrite dans un fichier ou dans le segment est mise à zéro avant d'être remplie. Tout changement de format augmente sa version et met à jour `docs/format_observation.md`.

## Modèle

- Mise à jour synchrone (D13) : lire l'état à `t`, écrire l'état à `t+1`. Avec plusieurs
  véhicules, calculer tous les écarts depuis l'état à `t` avant tout déplacement.
- Générateur aléatoire à graine explicite, pour rejouer une simulation à l'identique.
- Sorties destinées aux figures : fichiers texte (CSV) dans `donnees/`, paramètres et
  graine en en-tête. Les figures du rapport sont tracées par `outils/` (Python, analyse seulement, D39). L'affichage en direct et la relecture sont en C, dans `visu/` (tâche 5).

## Explication

Après chaque tâche, expliquer en quelques lignes ce qui change, pourquoi, et quelle
décision est appliquée. Vianney doit pouvoir refaire le travail seul.
