# Format des observations, version 1

Décision D35. Structures et tailles : `phase1_Route_et_Vehicules/include/observ.h`. Le même
format sert en mémoire (tampon partagé) et dans les fichiers `.obs` (option `-r`).

Règles :
- entiers et flottants de taille fixe, petit-boutistes (Linux x86-64) ;
- aucun remplissage caché : les tailles sont vérifiées à la compilation (`static_assert`) ;
- toute structure est mise à zéro avant d'être remplie ;
- tout changement augmente `OBS_VERSION` et met à jour ce fichier.

## Topologie (`ObsTopology`, 8 224 octets)

| Champ | Type | Sens |
|---|---|---|
| `magic` | `uint32` | `0x3153424F`, « OBS1 » en mémoire |
| `version` | `uint32` | 1 |
| `cell_count` | `int32` | nombre de cellules `L`, de 1 à 512 |
| `v_max` | `int32` | vitesse maximale |
| `ring` | `int32` | 1 pour l'anneau, 0 pour la route |
| `pad` | `int32` | 0 |
| `seed` | `uint64` | graine des tirages |
| `cells[512]` | 512 × 16 octets | cellules ; celles d'indice ≥ `cell_count` sont à zéro |

Une cellule (`ObsCell`, 16 octets) :

| Champ | Type | Route | Anneau |
|---|---|---|---|
| `x`, `y` | `float` × 2 | (i, 0) | (r cos θ, r sin θ), r = L / 2π, θ = 2πi / L |
| `kind` | `int32` | 0 (`CELL_ROAD`) | 1 (`CELL_RING`) |
| `next` | `int32` | i + 1, ou −1 pour la dernière | (i + 1) mod L |

Les coordonnées sont en unités de cellule. Elles ne servent qu'au dessin.

## Observation (`Observation`, en-tête de 72 octets, puis les véhicules)

| Champ | Type | Sens |
|---|---|---|
| `t` | `int64` | pas de temps |
| `arrivals`, `entries`, `exits`, `lost`, `passages` | `int64` × 5 | compteurs cumulés depuis t = 0 |
| `queue` | `int32` | véhicules en attente d'entrée |
| `active` | `int32` | véhicules sur la route |
| `processes` | `int32` | processus véhicules vivants ; 0 pour `sim` |
| `flags` | `int32` | 0 ; `OBS_LAST` (1) dans le marqueur de fin |
| `count` | `int32` | véhicules décrits |
| `end_cause` | `int32` | 0 ; cause de fin dans le marqueur |
| `vehicles[count]` | `count` × 16 octets | `id` (`int64`), `cell` (`int32`), `v` (`int32`), par `id` croissant |

`processes` est le seul champ qui diffère entre `sim` et `sim_proc` pour les mêmes paramètres
et la même graine (D28).

## Marqueur de fin

Un en-tête de 72 octets, sans véhicule : `flags = OBS_LAST`, `count = 0`, `t` = dernier t publié
(−1 si aucun), `end_cause` = 1 (fin normale), 2 (interruption) ou 3 (panne) ; les autres champs
sont à 0. Après une panne, l'état du pas en cours n'est pas publié (D36).

## Fichier `.obs`

1. la topologie complète ;
2. une observation par pas, de t = 0 au dernier pas, mise en régime (`-w`) comprise : en-tête,
   puis `count` véhicules ;
3. le marqueur de fin. Un fichier sans marqueur est un enregistrement interrompu.

## Lecture : `obs_dump`

```
./sim_proc -T 100 -r essai.obs
./obs_dump essai.obs             # --modele : sans le champ processes
```

Une ligne par observation ; chaque véhicule est écrit `id:cellule:vitesse`.

| Code | Sens |
|---|---|
| 0 | fichier complet, terminé par le marqueur, quelle que soit la cause de fin |
| 1 | format invalide, ou fichier illisible |
| 2 | enregistrement interrompu : fin de fichier avant le marqueur. Le contenu lu est affiché |

Sont invalides :
- un nombre magique ou une version inconnus ;
- `count` hors de [0, `cell_count`], un véhicule hors de [0, `cell_count` − 1] ;
- un `t` qui ne croît pas de 1 ;
- un drapeau inconnu, un marqueur avec des véhicules ou sans cause connue ;
- des données après le marqueur.
