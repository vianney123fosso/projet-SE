# Format des observations, version 6

Décision D35. Structures et tailles : `include/obs/observ.h`. Le même
format sert en mémoire (tampon partagé) et dans les fichiers `.obs` (option `-r`).

Règles :
- entiers et flottants de taille fixe, petit-boutistes (Linux x86-64) ;
- aucun remplissage caché : les tailles sont vérifiées à la compilation (`static_assert`) ;
- toute structure est mise à zéro avant d'être remplie ;
- tout changement augmente `OBS_VERSION` et met à jour ce fichier.

## Topologie (`ObsTopology`, 32 808 octets)

| Champ | Type | Sens |
|---|---|---|
| `magic` | `uint32` | `0x3153424F`, « OBS1 » en mémoire |
| `version` | `uint32` | 6 |
| `cell_count` | `int32` | nombre de cellules `L`, de 1 à `MAX_CELLS` = 1024 |
| `v_max` | `int32` | vitesse maximale |
| `ring` | `int32` | 1 pour l'anneau, 0 pour la route |
| `lanes` | `int32` | nombre de voies (1) |
| `branches` | `int32` | nombre de branches (0) |
| `pad` | `int32` | 0 |
| `seed` | `uint64` | graine des tirages |
| `cells[1024]` | 1024 × 32 octets | cellules ; celles d'indice ≥ `cell_count` sont à zéro |

Une cellule (`ObsCell`, 32 octets) :

| Champ | Type | Route | Anneau |
|---|---|---|---|
| `x`, `y` | `float` × 2 | (i, 0) | (r cos θ, r sin θ), r = L / 2π, θ = 2πi / L |
| `angle` | `float` | 0 | θ + π/2 (radians) |
| `kind` | `int32` | 0 (`CELL_ROAD`) | 1 (`CELL_RING`) |
| `lane` | `int32` | 0 | 0 |
| `branch` | `int32` | −1 | −1 |
| `next` | `int32` | i + 1, ou −1 pour la dernière | (i + 1) mod L |
| `alt_next` | `int32` | −1 | −1 |

Les coordonnées sont en unités de cellule. Elles ne servent qu'au dessin.

## Observation (`Observation`, en-tête de 272 octets, puis les véhicules)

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
| `alpha`, `p`, `gamma` | `double` × 3 | réglages en vigueur (tâche 9) |
| `queue_max` | `int32` | borne de la file |
| `switches` | `int32` | giratoire : 1 priorité à l'anneau, 2 sortie « tour », 4 rabattement « tour », 8 garantie, 16 tolérante, 32 anti-famine, 64 C3 ; 0 au témoin |
| `beta` | `double` | probabilité d'arrivée piétonne (tâche 10) |
| `ring_int`, `ring_ext` | `int32` × 2 | véhicules sur chaque voie d'anneau |
| `inner_cycle`, `pad3` | `int32` × 2 | 1 : voie intérieure pleine et à l'arrêt ; 0 |
| `amb_arrivals`, `amb_exits` | `int64` × 2 | ambulances entrées, sorties depuis t = 0 |
| `amb_avg_time` | `double` | temps de parcours moyen des ambulances sorties (0 si aucune) |
| `amb_active`, `amb_blocked` | `int32` × 2 | ambulances actives ; ambulances ralenties (`v <= 1`) derrière un véhicule normal sans priorité ambulance |
| `ped_queue[8]`, `ped_wave[8]`, `ped_half[8]` | `int32` × 24 | par flux : en file, en traversée, moitié occupée (0, 1, 2) |
| `ped_crossed`, `ped_lost` | `int64` × 2 | piétons traversés, perdus |
| `vehicles[count]` | `count` × 32 octets | `id` (`int64`), puis `cell`, `v`, `lane`, `dest`, `wait_steps`, `flags` (`int32`), par `id` croissant ; `lane` = 0 et `dest` = −1 sur la route à une voie ; `wait_steps` : pas consécutifs à v = 0 ; `flags` : 2 (ambulance), 4 (rangé ou cède le passage), bits 8 et 9 : état dynamique (0 `FLUID` v ≥ 2 ; 1 `SLOW` v = 1, ou v = 0 depuis moins de 10 pas ; 2 `FAMINE` v = 0 depuis 10 pas ou plus ; 3 `DEADLOCK` : voie d'anneau pleine et à l'arrêt) |

`processes` est le seul champ qui diffère entre `sim` et `sim_proc` pour les mêmes paramètres
et la même graine (D28).

## Marqueur de fin

Un en-tête de 272 octets, sans véhicule : `flags = OBS_LAST`, `count = 0`, `t` = dernier t publié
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
./obs_dump essai.obs             # --modele : sans le champ processes ; --reglages : réglages
```

Une ligne par observation ; chaque véhicule est écrit `id:cellule:vitesse`.

| Code | Sens |
|---|---|
| 0 | fichier complet, terminé par le marqueur, quelle que soit la cause de fin |
| 1 | format invalide, ou fichier illisible |
| 2 | enregistrement interrompu : fin de fichier avant le marqueur. Le contenu lu est affiché |

Sont invalides :
- un nombre magique ou une version inconnus ;
- `cell_count` hors de [1, 1024] ;
- `count` hors de [0, `cell_count`], un véhicule hors de [0, `cell_count` − 1] ;
- un `t` qui ne croît pas de 1, sauf `t = 0` (réinitialisation, voir les commandes) ;
- un drapeau inconnu, un marqueur avec des véhicules ou sans cause connue ;
- des données après le marqueur.

## Segment partagé (`ObsShared`, option `-g`)

Décisions D34, D36 à D38. Structure : `include/obs/obsbus.h`. Segment créé
par le parent (`memfd_create`), distinct de celui de la simulation. À la création, le parent vérifie
que `atomic_is_lock_free` est vrai pour `written` et `end_cause` (sinon erreur, code 1). Les fichiers
ouverts par le parent (`trace.csv`, `compteurs.csv` et `-r`) portent `FD_CLOEXEC` (mode `e` de
`fopen`, B16) : le consommateur n'en hérite pas.

| Champ | Écrit par | Sens |
|---|---|---|
| `topo` | parent, avant le lancement | topologie, comme en tête de fichier |
| `parent_pid` | parent, avant le lancement | pour reconnaître la mort du parent |
| `written` (atomique) | parent | observations publiées |
| `end_cause` (atomique) | parent | 0 tant que la simulation tourne, puis la cause de fin |
| `end_t` | parent | dernier t publié dans le tampon, −1 si aucun |
| `empty` | sémaphore, initialisé à K_obs | places libres |
| `full` | sémaphore, initialisé à 0 | observations publiées, plus le marqueur |
| `ring[K_obs]` | parent | tampon circulaire ; K_obs = `OBS_SLOTS` = 64 (provisoire) |

Le consommateur est compilé avec la même valeur de `OBS_SLOTS` ; `tap_attach` refuse un segment
dont la taille ne correspond pas.

**Lancement.** `programme --fd N --dossier D --cmd-fd M` (M : écriture du tube de commande, ci-dessous), par `fork` + `exec`, avant les véhicules. Le parent
ferme ensuite le descripteur et le segment est marqué `MADV_DONTFORK` : les véhicules n'y ont pas
accès. Un échec d'`exec` revient au parent par un tube `O_CLOEXEC` : erreur, code 1.

**Commandes** (affichage → parent, `include/obs/cmdbus.h`). Tube `O_NONBLOCK` ; messages `CmdMsg`
de 16 octets (`type`, `pad`, `value` en `double`) : α, p, γ (`CMD_SET_GAMMA`, borné à 0,25),
Q_max, les interrupteurs, priorité ambulance (`CMD_SET_PRIO_AMB`), injection d'une ambulance à
la prochaine entrée libre (`CMD_INJECT_AMB`), arrêt, réinitialisation (`CMD_RESET`, tâche 12).
Le parent seul les lit, en début de pas, borne les valeurs et les note dans `compteurs.csv`
(`# commande t=…`). En mode continu (`-T 0`) il n'avance que si moins de `LIVE_LEAD` = 2
observations sont en attente.

**Réinitialisation.** `CMD_RESET` : le parent arrête et attend les processus véhicules et piétons,
remet l'état à `t = 0` avec les réglages en vigueur et recrée les processus ; tampon, tube et
fichier `-r` restent ouverts. La suite publiée repart donc de `t = 0` : c'est le seul cas où `t` ne
croît pas de 1. Les CSV reçoivent une ligne `# reinitialisation apres t=…`. Les commandes envoyées
après `CMD_RESET` sont lues au pas suivant.

**Producteur** (le parent), pour chaque observation :
1. attendre `empty`, par tranches de 100 ms ; à chaque tranche, abandonner si Ctrl-C a été reçu,
   se détacher si le consommateur est terminé ;
2. copier dans `ring[written mod K_obs]` et mettre à jour `end_t = t` ;
3. incrémenter `written`, **puis** poster `full`.

À la fin : écrire `end_cause`, puis poster `full` une fois de plus.

**Consommateur**, à chaque réveil sur `full` :
- `read < written` : copier `ring[read mod K_obs]`, incrémenter `read`, poster `empty` ;
- `read = written` : c'est le marqueur de fin.

`written` est incrémenté avant `full` : un réveil dû à une observation trouve toujours
`read < written`. Le marqueur ne se confond donc jamais avec une observation, et n'a pas besoin
de place dans le tampon.

Si `getppid()` diffère de `parent_pid` et qu'il ne reste rien à lire, le parent est mort :
enregistrement interrompu.

**Borne d'avance.** Au plus K_obs observations publiées et non lues ; l'état de la simulation a au
plus K_obs + 1 pas d'avance sur la dernière observation lue.

`obs_dump --fd N --dossier D` est le consommateur de référence : il écrit `D/direct.obs`,
identique octet par octet au fichier de `-r` quand la simulation finit normalement.

```
./sim_proc -T 100 -g ./obs_dump -r donnees/ref.obs
cmp donnees/ref.obs donnees/direct.obs
```
