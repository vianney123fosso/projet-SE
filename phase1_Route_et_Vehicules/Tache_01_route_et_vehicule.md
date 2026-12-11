# Tâche 1 — une route, un véhicule, un affichage

Objectif : voir bouger un véhicule sur une route de cellules. Rien d'autre pour l'instant.

## Ce que le programme doit faire

1. Représenter une route de `L = 50` cellules, numérotées de 0 à 49.
2. Représenter un véhicule avec une position `x` et une vitesse `v`. Il part de la cellule 0 avec `v = 0`.
3. À chaque pas de temps, appliquer dans l'ordre :
   - accélération : `v` augmente de 1, sans dépasser `vmax = 5` ;
   - déplacement : `x` augmente de `v`.
   (La sécurité et l'aléa viennent plus tard : il n'y a qu'un véhicule et rien devant lui.)
4. Afficher la route à chaque pas, une ligne par pas, avec le véhicule à sa position. Par exemple `.` pour une cellule vide et `#` pour le véhicule.
5. Arrêter quand le véhicule dépasse la dernière cellule (il sort).

Langage : au choix, tu me dis lequel. Les noms des variables et la structure sont à toi.

## Ce que tu dois obtenir

- Les positions successives sont 0, 1, 3, 6, 10, 15, 20, 25, ... (la vitesse monte de 1 en 1 puis reste à 5).
- Le véhicule sort de la route au bout d'environ 13 pas.
- Les lignes affichées, mises les unes sous les autres, font apparaître la trajectoire dans l'espace et le temps.

## Points à te poser en codant (à noter dans le journal si tu as un avis)

- Que faire quand `x + v` dépasse la dernière cellule ? Le véhicule sort-il ou s'arrête-t-il au bord ?
- Où se place l'étape « sécurité » dans ton code, même si elle ne fait rien encore ?
- Comment ton code est-il organisé pour ajouter plus tard d'autres véhicules ?

## Quand tu as fini

Envoie-moi ton code et la sortie du programme. Je ne corrige que ce qui coince, et on passe à la tâche 2 (plusieurs véhicules sur la route et règle de sécurité).
