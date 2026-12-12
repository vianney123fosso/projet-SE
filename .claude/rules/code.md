---
paths:
  - "phase*/**"
  - "outils/**"
---

# Règles pour le code

## Construction et vérification

- C11 : `-Wall -Wextra -Werror -pedantic -std=c11` (voir le `makefile` de la phase).
- Après chaque tâche, la régression complète dans les trois modes, sorties montrées :
  - `make clean && make check`
  - `make clean && make check MODE=verifs`
  - `make clean && make check MODE=debug`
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

## Modèle

- Mise à jour synchrone (D13) : lire l'état à `t`, écrire l'état à `t+1`. Avec plusieurs
  véhicules, calculer tous les écarts depuis l'état à `t` avant tout déplacement.
- Générateur aléatoire à graine explicite, pour rejouer une simulation à l'identique.
- Sorties destinées aux figures : fichiers texte (CSV) dans `donnees/`, paramètres et
  graine en en-tête. Le code C ne trace pas de figures ; `outils/` s'en charge.

## Explication

Après chaque tâche, expliquer en quelques lignes ce qui change, pourquoi, et quelle
décision est appliquée. Vianney doit pouvoir refaire le travail seul.
