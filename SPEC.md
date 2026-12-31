# SPEC.md — spécification du modèle et du code

État au 2026-12-11 (règle de mise à jour écrite après validation de la spec de la tâche 2). Ce fichier ne contient que ce qui est décidé (numéros de décision de `journal.md`). Ce qui n'est pas décidé est marqué « à décider » et ne s'implémente pas.

## 1. Objet
Simuler le trafic d'une route, puis d'un giratoire. Pour l'instant : une route linéaire ouverte, une voie, un sens (D17).

## 2. Route (D1, D9, D12)
- Espace discret : `L` cellules de taille fixe, numérotées de 0 à `L−1`, route linéaire non circulaire.
- Une entrée au début, une sortie à la fin. Le nombre de véhicules varie.
- Une cellule contient au plus un véhicule.
- Taille de cellule : à décider.
- Valeurs provisoires pour les essais : `L = 50` (tâche 1), `L = 30` par défaut (tâche 2).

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
- Facteur aléatoire : probabilité `p`, paramètre ; valeur par défaut provisoire `p = 0`.

## 5. Règle de mise à jour (D4, D6, D7, D13, D15, D18 à D21, D27)
Détail de l'implémentation et découpage : `phase1_Route_et_Vehicules/Tache_02_plusieurs_vehicules.md`.

### 5.1 État à `t`
- Véhicules actifs, chacun avec `(x_i(t), v_i(t))`, rangés dans une réserve fixe de `N_MAX = L` emplacements (D19). Aucun ordre n'est maintenu entre eux.
- Grille d'occupation : `occ_t(c)` = indice du véhicule en case `c`, ou `−1` si la case est libre, pour `0 ≤ c ≤ L−1`.
- File d'attente à l'entrée : `Q(t)`, avec `0 ≤ Q(t) ≤ Q_max` (D20).

### 5.2 Écart (D18)
Pour un véhicule en `x`, avec `l = 1` (D12) :

    g(x) = max { k ∈ {0, …, vmax} : les cases x+1, …, x+k sont libres à t }

Une case d'indice `≥ L` compte comme libre. Si un véhicule est à portée en `x_m`, `g = x_m − x − 1` ; sinon `g = vmax` (véhicule de tête compris). Le meneur n'est pas une donnée du véhicule : il se déduit de la grille.

### 5.3 Un pas, de `t` à `t+1`
1. **Nouvelles vitesses**, calculées sur l'état à `t` seul, pour chaque véhicule actif `i` (D4) :
   1. accélération (D6) : `a_i = min(v_i(t) + 1, vmax)` ;
   2. décélération de sécurité (D7, D18) : `b_i = min(a_i, g(x_i(t)))` ;
   3. facteur aléatoire (D27) : `ξ_i = tirage(graine, id_i, t)`, uniforme dans [0, 1) ; si `ξ_i < p`, alors `c_i = max(b_i − 1, 0)`, sinon `c_i = b_i`.

   Les `c_i` sont rangées à part. Ni les positions ni la grille ne changent à cette étape (D13).
2. **Déplacement** : `x_i(t+1) = x_i(t) + c_i`, `v_i(t+1) = c_i`.
3. **Sorties** (D9) : un véhicule avec `x_i(t+1) ≥ L` devient inactif.
4. **Grille** : `occ_{t+1}` est reconstruite à partir des positions.
5. **Arrivée** (D20, D27) : si `tirage(graine, 0, t) < α`, un véhicule arrive ; il rejoint la file si `Q < Q_max`, sinon il est perdu et compté.
6. **Entrée** (D21) : si la case 0 est libre et `Q > 0`, un véhicule est activé en `x = 0` avec `v = min(v_inj, g(0))`, l'écart étant lu sur `occ_{t+1}` ; `Q` diminue de 1.

Erreur à éviter : déplacer un véhicule puis calculer l'écart d'un autre sur la nouvelle position. C'est une mise à jour séquentielle, contraire à D13.

Paramètres de cette règle : `L`, `vmax`, `p`, `α`, `v_inj`, `Q_max`, graine. Valeurs par défaut provisoires : fichier de la tâche 2, §4.

### 5.4 Propriétés (à reprendre dans le rapport, chapitre du modèle)
**Proposition 1 (exclusion et ordre conservés).** Si l'exclusion (D15) est vraie à `t`, elle est vraie à `t+1`. De plus, deux véhicules restés sur la route gardent leur ordre : `x_j(t) > x_i(t)` implique `x_j(t+1) > x_i(t+1)`.

*Preuve.* Les étapes 1.2 et 1.3 donnent `0 ≤ v_i(t+1) ≤ g(x_i(t))` : la décélération borne la vitesse par l'écart, et l'aléa ne fait que la diminuer sans la rendre négative. Soient `i ≠ j` deux véhicules actifs à `t`, avec `x_j(t) > x_i(t)` (positions distinctes par exclusion à `t`). Par définition de l'écart, les cases `x_i(t)+1, …, x_i(t)+g(x_i(t))` sont libres à `t`. Comme la case `x_j(t)` est occupée et que `x_j(t) > x_i(t)`, on a `x_j(t) ≥ x_i(t) + g(x_i(t)) + 1`. Donc
`x_i(t+1) ≤ x_i(t) + g(x_i(t)) < x_j(t) ≤ x_j(t+1)`, la dernière inégalité venant de `v_j(t+1) ≥ 0`. Les deux véhicules occupent des cases différentes à `t+1`, dans le même ordre. Les sorties retirent des véhicules sans créer de conflit. L'entrée ne se fait que si la case 0 est libre dans `occ_{t+1}`. L'exclusion vaut donc à `t+1`. □

Par récurrence, si la configuration initiale respecte l'exclusion (route vide, ou placement manuel vérifié), l'exclusion est vraie à tout `t`. L'absence de collision est donc démontrée, et non posée (D15).

**Corollaire (D16).** Un véhicule ne franchit en un pas que des cases libres à `t`. Ces cases sont `x_i(t)+1, …, x_i(t+1)`, avec `v_i(t+1) ≤ g(x_i(t))`, et elles sont libres par définition de l'écart. Sur une voie unique, D16 n'impose donc rien de plus que la règle de décélération.

**Remarque (D21).** Soit un véhicule entré à `t+1` avec `v = min(v_inj, g(0))`, donc `v ≤ g(0)`. Au pas suivant, la grille lue est `occ_{t+1}` ; pour `p = 0`, on a donc `v(t+2) = min(v + 1, vmax, g(0)) ≥ v`. L'entrée n'impose aucun freinage forcé (test V10 de la tâche 2).

Non traité : la forme de l'écart pour `l > 1` (`x_m − l_m − x` si `x` est l'avant du véhicule). Elle n'est pas décidée.

## 6. Arrivées et sorties (D9, D10, D20, D21)
- Arrivées : processus de Bernoulli de probabilité `α` par pas, au plus une arrivée par pas (D20).
- File d'attente hors route de capacité `Q_max` ; une arrivée qui trouve la file pleine est perdue et comptée (D20).
- Entrée en case 0 si elle est libre après les déplacements, avec `v = min(v_inj, g(0))` (D21).
- Un véhicule qui dépasse la dernière cellule sort de la route (D9).
- Destination : tirée d'un modèle statistique, à choisir plus tard (D10).

## 7. Limites du modèle à documenter
- Freinage instantané irréaliste (D7).
- Mise à jour synchrone : un véhicule ne profite pas de la place libérée au même pas (D13).
- Tirages pseudo-aléatoires (D27) : fonction déterministe de (graine, id, t). L'indépendance de H-03 n'est qu'approchée.
- Arrivées : au plus une par pas (Bernoulli, D20).
- Accélération fixe (D6).

## 8. Évolutions envisagées (rien de décidé)
- Cellules plus fines, véhicules occupant plusieurs cellules, tailles différentes.
- Giratoire circulaire, piétons, lien avec les processus (`fork`, ressources partagées).

## 9. Sortie attendue du programme
- Affichage d'une ligne par pas de temps, une cellule par caractère.
- Tâche 2 : une ligne par pas avec la vitesse de chaque véhicule (un chiffre) et les compteurs ; fichiers `trace.csv` et `compteurs.csv`.
- Résultats mesurables (débit, vitesse moyenne) : à définir avec les critères de validation (D5).
- Tâche 5 : `-r fichier` enregistre une observation par pas, terminée par un marqueur de fin (format : `docs/format_observation.md`) ; `-g programme` lance un consommateur de la ressource observable (D33 à D38). Sans ces options, la sortie est inchangée.
- Ctrl-C : `sim` et `sim_proc` terminent le pas en cours, ferment les fichiers et rendent le code 0 (D37).
- Canal de commande en direct (`--cmd-fd`, `include/obs/cmdbus.h`, R65) : tube non bloquant lu par le parent seul en début de pas (`CmdMsg` de 16 octets). Commandes ajoutées :
  - `CMD_RESET` (tâche 12) : arrête et attend les processus véhicules et piétons, remet l'état à `t = 0` en conservant les réglages en vigueur, puis recrée les processus. Le tampon partagé, le tube et le fichier `.obs` restent ouverts ; `t = 0` est accepté après un autre pas lors de la relecture.
  - Exclusion mutuelle `--garantie` / `--tolerante` (R70, R71) : en CLI comme via `CMD_SET_GARANTIE` et `CMD_SET_TOLERANTE`, activer l'une désactive l'autre.
  - Commandes ambulance (tâche 13, route à 2 voies et `--giratoire`, R64) : `CMD_SET_GAMMA` (`γ ∈ [0.0, 0.25]`), `CMD_SET_PRIO_AMB` (`0` ou `1` : active ou coupe la cession devant une ambulance), `CMD_INJECT_AMB` (demande d'injection d'une ambulance à la prochaine entrée libre). En CLI, `--giratoire` conserve `γ = 0` par défaut.
- Format d'observation (`OBS_VERSION = 6`, en-tête de 272 octets, `docs/format_observation.md`) : expose `amb_arrivals`, `amb_exits`, `amb_avg_time`, `amb_active`, `amb_blocked` (ambulances à `v <= 1` derrière un véhicule normal lorsque la priorité ambulance est coupée) et le drapeau `OBS_VEH_YIELDING` (`4`) sur un véhicule rangé ou cédant le passage.

## 10. Tâches
| N° | Tâche | État |
|---|---|---|
| 1 | Une route, un véhicule, un affichage (`Tache_01_route_et_vehicule.md`) | validée le 11/12 |
| 2 | Plusieurs véhicules, décélération, aléa, entrée et sortie (`Tache_02_plusieurs_vehicules.md`, sous-tâches 2.1 à 2.6) | validée le 11/12 |
| 3 | Un processus par véhicule (`Tache_03_processus.md`) | terminée le 11/12 |
| 4 | Critères de validation et mesures (D5) | à faire |
| 5 | Interface graphique (`Tache_05_interface.md`, sous-tâches G0 à G4) | G0 à G4 : terminées le 12/12 ; G3, G4 : validées le 13/12 |

Le facteur aléatoire (D4 étape 3) est traité à la sous-tâche 2.4, l'entrée et la sortie aux sous-tâches 2.3 et 2.5.
