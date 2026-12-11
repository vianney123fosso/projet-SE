# SPEC.md — spécification du modèle et du code

État au 2026-12-11. Ce fichier ne contient que ce qui est décidé (numéros de décision de `journal.md`). Ce qui n'est pas décidé est marqué « à décider » et ne s'implémente pas.

## 1. Objet
Simuler le trafic d'une route, puis d'un giratoire. Pour l'instant : une route linéaire ouverte, une voie, un sens (D17).

## 2. Route (D1, D9, D12)
- Espace discret : `L` cellules de taille fixe, numérotées de 0 à `L−1`, route linéaire non circulaire.
- Une entrée au début, une sortie à la fin. Le nombre de véhicules varie.
- Une cellule contient au plus un véhicule.
- Taille de cellule : à décider.
- Valeur provisoire pour les essais : `L = 50`.

## 3. Véhicule (D12, D14)
- État : position `x` (cellule de l'avant du véhicule), vitesse `v` (en cellules par pas).
- Paramètres : longueur `l` (en cellules), accélération (constante, D6).
- Départ : véhicules identiques, un véhicule par cellule (`l = 1`).
- Destination : champ différé, ajouté quand elle servira (D14). Absente du code actuel.
- À décider : durée d'un pas.

## 4. Règles de comportement
- Exclusion : une cellule contient au plus un véhicule à chaque instant (D15). L'absence de collision en découle (propriété à démontrer, pas une règle à coder en plus ; le code la vérifie par `assert`).
- Un véhicule ne franchit plusieurs cellules que si toutes sont libres au sens de l'état à `t` (D13, D16).
- Vitesse bornée : `0 ≤ v ≤ vmax` (D15). Valeur provisoire pour les essais : `vmax = 5`.
- Accélération fixée à 1 cellule par pas (D6).
- Freinage non borné : un véhicule peut passer de n'importe quelle vitesse à 0 en un pas (D7).

## 5. Ordre de calcul (D4, D13)
Pour chaque véhicule, à partir de l'état à `t`, vers l'état à `t+1` :
1. accélération ;
2. décélération (sécurité) ;
3. facteur aléatoire ;
4. nouvelle position.

Tous les véhicules lisent l'état à `t` et écrivent l'état à `t+1` (mise à jour synchrone). La formule exacte de chaque étape est à écrire par Vianney (tâche 2) avant implémentation. Probabilité du facteur aléatoire : à décider.

## 6. Arrivées et sorties (D9, D10)
- Un véhicule entre à la cellule d'entrée. Que se passe-t-il si elle est occupée : à décider.
- Loi des arrivées : modèle statistique, probablement Poisson, à choisir plus tard.
- Destination : tirée d'un modèle statistique, à choisir plus tard.
- Un véhicule qui dépasse la dernière cellule sort de la route.

## 7. Limites du modèle à documenter
- Freinage instantané irréaliste (D7).
- Mise à jour synchrone : un véhicule ne profite pas de la place libérée au même pas (D13).
- Accélération fixe (D6).

## 8. Évolutions envisagées (rien de décidé)
- Cellules plus fines, véhicules occupant plusieurs cellules, tailles différentes.
- Giratoire circulaire, piétons, lien avec les processus (`fork`, ressources partagées).

## 9. Sortie attendue du programme
- Affichage d'une ligne par pas de temps, une cellule par caractère.
- Résultats mesurables (débit, vitesse moyenne) : à définir avec les critères de validation (D5).

## 10. Tâches
| N° | Tâche | État |
|---|---|---|
| 1 | Une route, un véhicule, un affichage (`Tache_01_route_et_vehicule.md`) | code terminé le 07/12, validation de Vianney à consigner |
| 2 | Écrire la règle de mise à jour pour un véhicule, puis plusieurs avec sécurité | à faire |
| 3 | Entrée et sortie | à faire |
| 4 | Critères de validation et mesures | à faire |

À clarifier : le facteur aléatoire (D4 étape 3) n'a pas encore de tâche ; le cahier de correction de la tâche 1 le rattachait à « tâche 3 », qui est ici l'entrée et la sortie.
