# Tâche 6 — Socle unifié, moteur sur graphe et migration `OBS_VERSION = 2`

> Fiche d'exécution pour l'agent de code. Prérequis : polissage (`TACHE_POLISSAGE.md`) terminé et validé.

## 0. Règles strictes et interdictions

1. **Lire les fichiers existants avant toute modification.** Ne jamais inventer de signature, de constante ou de comportement.
2. **Zéro changement de modèle mathématique.** La Tâche 6 est une refonte structurelle : sur route 1 voie et anneau (`D29`, `D30`), `./sim` et `./sim_proc` doivent produire des `trace.csv` et `compteurs.csv` **identiques bit pour bit** (`cmp -s`) à ceux de la phase 1, pour les mêmes paramètres et la même graine (`D28`).
3. **Langage C11 strict (`D39`)** : `-Wall -Wextra -Werror -pedantic -std=c11`.
4. **Isolation graphique absolue (`D33`–`D35`)** : aucun `#include <raylib.h>` hors de `visu/render/` et `visu/main.c`. `visu/source.c` et `visu/timeline.c` restent compilables et testés sans fenêtre.
5. **Aucun commit automatique et aucun `git push`.**

---

## 1. Objectifs de la tâche

1. Unifier le dépôt à la racine (`D40` / `R44`) et supprimer la dépendance au sous-dossier `phase1_Route_et_Vehicules/`.
2. Remplacer l'indexation linéaire `x + 1` par un **graphe de cellules** (`Cell`), dimensionné à `MAX_CELLS = 1024` et `MAX_VEHICLES = 1024`.
3. Effectuer la migration unique du format d'observation vers **`OBS_VERSION = 2`** (fichier `.obs` et tampon partagé `obsbus`).
4. Centraliser les paramètres déterminants dans `include/config.h`, baliser tout le code SE avec `[CODE CRITIQUE SE : ...]` et créer `docs/code_critique.md`.
5. Poser dans `visu/` le cloisonnement `source.c` / `render/`, la palette HEX désaturée (`epure`) et la `Camera2D`.

---

## 2. Arborescence unifiée cible

Réorganiser le code de `phase1_Route_et_Vehicules/` vers la racine :

```text
.
├── makefile                  un seul makefile (normal, verifs, debug, k1, visu, check, check-tache6, demo-tache6)
├── include/
│   ├── config.h              toutes les constantes et paramètres déterminants commentés
│   ├── modele/               graphe.h, sim.h, alea.h, topo.h
│   ├── se/                   proc.h, interrupt.h
│   ├── obs/                  observ.h, obsbus.h
│   └── io/                   cli.h, output.h, render.h
├── src/
│   ├── main_seq.c            binaire ./sim
│   ├── main_proc.c           binaire ./sim_proc
│   ├── modele/               graphe.c, sim.c, alea.c, topo_route.c
│   ├── se/                   proc.c, interrupt.c
│   ├── obs/                  observ.c, obsbus.c
│   └── io/                   cli.c, output.c, render.c
├── visu/
│   ├── main.c
│   ├── source.c              consommateur / tampon (ZERO raylib)
│   ├── timeline.c            historique et lecture (ZERO raylib)
│   ├── layout.c              calculs géométriques (ZERO raylib)
│   ├── render/               theme.h, camera.c, style_epure.c, hud.c
│   ├── raylib/               (déplacé depuis phase1_Route_et_Vehicules/visu/raylib/)
│   └── police/               (déplacé depuis phase1_Route_et_Vehicules/visu/police/)
├── tools/                    obs_dump.c
├── tests/                    tous les tests C et shell mis à jour vers les nouveaux chemins
├── demos/                    demo_tache6.sh
└── docs/                     + docs/code_critique.md, mise à jour docs/format_observation.md
```

* Mettre à jour les chemins dans les scripts `tests/*.sh`, `outils/mesures_anneau.py`, `README.md`, `CLAUDE.md`, `.claude/rules/code.md` et `.claude/skills/fin-session/SKILL.md`.
* Supprimer `phase1_Route_et_Vehicules/` une fois tous ses fichiers migrés (conserver les fiches `Tache_01` à `Tache_05` dans `docs/archives/`).

---

## 3. Spécification technique

### 3.1 `include/config.h`
Regrouper en un seul fichier toutes les constantes du projet, chacune commentée avec son rôle et son option CLI associée :
* `MAX_CELLS 1024`, `MAX_VEHICLES 1024`
* `ROAD_LENGTH_DEFAULT 30`, `V_MAX_DEFAULT 5`, `V_MAX_LIMIT 9`
* `OBS_SLOTS 64` (redéfinissable par `-DOBS_SLOTS=1` en build `k1`), `OBS_HISTORY_MAX 1000`
* `WAIT_SLICE_MS 100` (tranche `sem_timedwait` de `D31` et `D38`)

### 3.2 Graphe de cellules (`include/modele/graphe.h`, `src/modele/graphe.c`)
Définir la structure générique de cellule :

```c
typedef enum {
    CELL_ROAD = 0,
    CELL_RING = 1,
    CELL_ENTRY = 2,
    CELL_EXIT = 3,
    CELL_CONFLICT = 4,
    CELL_CROSSWALK = 5
} CellType;

typedef struct {
    int32_t id;          /* indice dans le graphe [0, cell_count - 1] */
    CellType type;
    int32_t lane;        /* indice de voie (0 = droite / externe) */
    int32_t branch;      /* indice de branche (-1 sur route simple ou anneau) */
    int32_t next;        /* successeur principal, -1 si sortie */
    int32_t alt_next;    /* bifurcation (giratoire), -1 sinon */
    int32_t left;        /* cellule voisine à gauche (2 voies), -1 sinon */
    int32_t right;       /* cellule voisine à droite (2 voies), -1 sinon */
    float x, y;          /* coordonnées de dessin en unités de cellule */
    float angle;         /* orientation tangente en radians */
} Cell;
```

* `topo_route.c` construit le graphe pour la route 1 voie (`next = i + 1`, `next = -1` en `L - 1`, `angle = 0.0f`) et pour l'anneau (`next = (i + 1) % L`, coordonnées circulaires, tangente exacte).
* La fonction `gap` et le déplacement dans `sim.c` suivent désormais `cells[c].next` au lieu de `x + 1`.
* **Attention au mode anneau (`D29`)** : un véhicule seul sur l'anneau s'arrête avant sa propre cellule (`gap <= L - 1`) ; les passages sont comptés quand la transition traverse la frontière `L - 1 -> 0`.

### 3.3 Format d'observation `OBS_VERSION = 2` (`include/obs/observ.h`)
Migrer en une seule fois vers `OBS_VERSION = 2` avec `static_assert` sur toutes les tailles (aucun padding caché, `memset` à 0 avant remplissage) :
* `OBS_MAGIC` inchangé (`0x3153424Fu`), `OBS_VERSION 2`.
* `ObsCell` (32 octets) : `float x, y, angle; int32_t kind, lane, branch, next, alt_next;`.
* `ObsTopology` : `cells[MAX_CELLS]`, plus `int32_t lanes` (`1` en T6) et `int32_t branches` (`0` en T6).
* `ObsVehicle` (32 octets) : `int64_t id; int32_t cell, v, lane, dest, wait_steps, flags;` (en T6 : `lane = 0`, `dest = -1`, `wait_steps = 0`, `flags = 0`).
* `Observation` : `vehicles[MAX_VEHICLES]`.
* Mettre à jour `src/obs/observ.c`, `src/obs/obsbus.c`, `tools/obs_dump.c` et `docs/format_observation.md`.

### 3.4 Lisibilité et balisage `[CODE CRITIQUE SE]`
* En-tête court de 4 à 6 lignes en haut de chaque `.c` / `.h` (*Rôle*, *Décisions*, *Invariants*, *Fonctions clés*).
* Baliser les primitives SE dans `src/se/proc.c`, `src/se/interrupt.c` et `src/obs/obsbus.c` avec le format exact :
  ```c
  /* [CODE CRITIQUE SE : <Nom court> — <Dxx>]
   * Problème : ...
   * Mécanisme : ...
   * Invariant garanti : ...
   * Paramètre clé : ... (voir include/config.h)
   */
  ```
* Créer `docs/code_critique.md` listant chaque bloc `[CODE CRITIQUE SE]` (fichier, fonction, décision, rôle pour la soutenance).

### 3.5 Observation et affichage (`visu/`)
* Séparer strictement `visu/source.c`, `visu/timeline.c`, `visu/layout.c` (sans raylib) et `visu/render/`.
* Initialisation raylib dans `visu/main.c` : `FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE`, `SetTargetFPS(60)`.
* `visu/render/theme.h` : palette HEX désaturée (`#3A3D42` asphalte, `#E8E6DF` marquages, `#B8B5AD` trottoirs, `#6E8B5E` herbe, `#1E2024` HUD). Interdiction des couleurs brutes `RED`, `GREEN`, `BLUE`, `GRAY`.
* `visu/render/camera.c` : `Camera2D` avec zoom molette centré sur le curseur, déplacement (pan) par clic gauche maintenu, touche `R` pour recentrer.
* `visu/render/style_epure.c` : rendu propre de la route 1 voie et de l'anneau avec la nouvelle palette (sans régression fonctionnelle sur pause, pas à pas, vitesse, `F12`, bouton Arrêt).

---

## 4. Tests et critères de fin

1. **Avant de migrer**, générer une référence de la phase 1 sur 3 scénarios (route ouverte, route pleine, anneau) dans un dossier temporaire `/tmp/ref_phase1`.
2. **Après migration**, comparer les CSV de `./sim` et `./sim_proc` à `/tmp/ref_phase1` avec `cmp -s` : **zéro différence**.
3. Ajouter dans le `makefile` :
   * `make check-tache6` : lance `test_graphe` (nouveau test unitaire sur `Cell` et `topo_route`), `test_visu`, `test_observ`, et la comparaison `sim` ≡ `sim_proc` sur route et anneau.
   * `make demo-tache6` : compile et ouvre `visu` en direct sur une route 1 voie (`./sim_proc -L 60 -a 0.6 -p 0.3 -T 500 -g ./visu/visu`).
4. **Régression complète obligatoire (montrer les sorties intégrales)** :
   * `make clean && make check`
   * `make clean && make check MODE=verifs`
   * `make clean && make check MODE=debug`
   * `make visu`
   * `grep -rn "CODE CRITIQUE SE" src/ include/`

## 5. Livrable attendu

1. Guide de vérification en 5 lignes (1 commande build, 1 commande `make check-tache6`, 1 commande `make demo-tache6` + ce qui doit être visible à l'écran).
2. Preuve `cmp -s` de non-régression bit-à-bit contre `/tmp/ref_phase1`.
3. `git status` et proposition de messages de commit au format `docs/methode.md`.