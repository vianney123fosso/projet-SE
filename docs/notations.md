# Notations

Toute grandeur du rapport ou du code figure ici avant d'être utilisée.

Nature : **paramètre** (fixé avant la simulation), **état** (évolue), **observable**
(calculée à partir des états).

| Symbole | Nom dans le code | Signification | Nature | Unité modèle | Unité physique | Décision |
|---------|------------------|---------------|--------|--------------|----------------|----------|
| `L` | `road_length` | nombre de cellules de la route (provisoire : 50 en tâche 1, 30 par défaut en tâche 2) | paramètre | cellule | m (× Δx) | D1 |
| `Δx` | — | longueur d'une cellule | paramètre | — | m | à fixer |
| `Δt` | — | durée d'un pas | paramètre | — | s | à fixer |
| `t` | `t` | temps discret | état | pas | s (× Δt) | |
| `x` | `x` | position de l'avant du véhicule | état | cellule | m | D14 |
| `v` | `v` | vitesse | état | cellule/pas | m/s | D14, D15 |
| `vmax` | `v_max` | vitesse maximale (provisoire : 5) | paramètre | cellule/pas | m/s | D15 |
| `a` | — | accélération (= 1) | paramètre | cellule/pas² | m/s² | D6, D14 |
| `l` | — (`l = 1`, D12) | longueur du véhicule (= 1) | paramètre | cellule | m | D12, D14 |
| — | `active` | véhicule présent sur la route | état | booléen | — | D9 |
| `p` | `p` | probabilité du facteur aléatoire (défaut provisoire : 0) | paramètre | — | — | D4, tâche 2 |
| `α` | `alpha` | probabilité d'arrivée par pas (défaut provisoire : 0,3) | paramètre | — | véh./s (α/Δt) | D20 |
| `v_inj` | `v_inj` | vitesse maximale à l'entrée (défaut provisoire : 0) | paramètre | cellule/pas | m/s | D21 |
| `Q_max` | `queue_max` | capacité de la file d'attente à l'entrée (défaut provisoire : 10) | paramètre | véhicule | — | D20 |
| `T` | `steps` | nombre de pas simulés (défaut provisoire : 50) | paramètre | pas | s (× Δt) | tâche 2 |
| — | `seed` | graine des tirages, `uint64_t` (défaut provisoire : 1) | paramètre | — | — | D27 |
| `C1` | littéral dans `alea.c` | constante impaire `0xD1B54A32D192ED03` multipliant `id` (sans source, choisie par Vianney) | paramètre | — | — | D27 |
| `C2` | littéral dans `alea.c` | constante impaire `0x8CB92BA72F3D8DD7` multipliant `t` (sans source, choisie par Vianney) | paramètre | — | — | D27 |
| `N_MAX` | — | nombre d'emplacements de la réserve de véhicules (= L) | paramètre | véhicule | — | D19 |
| `occ_t(c)` | `occ` | occupation de la case `c` à `t` : indice du véhicule ou `CELL_FREE` (−1) | état | — | — | D18 |
| `g(x)` | `gap` | écart : cases libres devant `x`, plafonné à `vmax` | état (déduit de `occ`) | cellule | m | D18 |
| `Q` | `queue` | véhicules en attente d'entrée | état | véhicule | — | D20 |
| `ξ` | `tirage` | tirage dans [0, 1), fonction de (`seed`, `id`, `t`) | état (aléatoire) | — | — | D27 |
| — | `id` | numéro unique d'un véhicule, croissant à chaque entrée | état | — | — | tâche 2 |
| — | `arrivals`, `entries`, `exits`, `lost` | compteurs cumulés | observable | véhicule | — | D20, tâche 2 |
| `L_MAX` | `ROAD_LENGTH_MAX` | borne de `L` (512), taille du segment partagé | paramètre | cellule | — | D24 |
| — | `alive` | processus véhicules créés et pas encore attendus (affiché `proc=`) | observable | processus | — | V12 |
| — | `fork_failures` | échecs de `fork` à l'entrée (affiché `echecs_fork=`) | observable | — | — | spec phase 3 |
| — | `placed` | véhicules posés à la main au départ (tests), sert uniquement au contrôle V4 | observable | véhicule | — | RISQUES.md R20 |
| — | `ring` (`-A`) | mode anneau : positions modulo `L`, aucune arrivée | paramètre | booléen | — | D29 |
| — | `start` (`-c`) | configuration de départ : vide, pleine, aléatoire, bouchon (véhicules à l'arrêt) | paramètre | — | — | D30 |
| `N` | `initial_count` (`-N`) | nombre de véhicules au départ (aléatoire, bouchon) ; constant sur l'anneau | paramètre | véhicule | — | D29 |
| `T0` | `warmup` (`-w`) | pas de mise en régime, non écrits dans les fichiers | paramètre | pas | s (× Δt) | D29 |
| — | `passages` | véhicules ayant franchi la limite `x = L` (sortie, ou retour en 0 sur l'anneau) | observable | véhicule | — | D29 |
| `x_m`, `K` | — | point de mesure et nombre de passages pour le débit de sortie d'un bouchon (`outils/mesures_anneau.py`, provisoires) | paramètre de mesure | cellule, véhicule | — | D5 (ouverte) |
| `K_obs` | `OBS_SLOTS` | emplacements du tampon de la ressource observable (provisoire : 64) | paramètre | observation | — | D34 |
| `M_obs` | `SOURCE_HISTORY` | observations gardées par `visu` pour revenir en arrière en direct (1 000, confirmé en G4 : 8,3 Mo au plus) | paramètre | observation | — | tâche 5 |
| — | `Observation` | état visible à `t` : compteurs, véhicules (id, cellule, vitesse), processus vivants | observable | — | — | D35 |
| — | `ObsTopology` | cellules, coordonnées de dessin, types, successeurs | paramètre | — | — | D35 |
| — | `written` | observations publiées dans le tampon | observable | observation | — | D34 |
| — | `end_cause` | cause de fin : normale, interruption, panne | observable | — | — | D35 |
| `ρ` | — | densité | observable | véh./cellule | véh./km | |
| `J` | — | débit | observable | véh./pas | véh./h | |
| `n` | — | nombre de voies (sens à préciser, voir consignes) | paramètre | — | — | consigne |

## Route à deux voies et ambulance (tâche 7)

| Grandeur | Code | Classe | Unité |
|----------|------|--------|-------|
| nombre de voies | `lanes` (`-k`) | paramètre | — |
| probabilité qu'un entrant soit une ambulance | `gamma` (`-G`) | paramètre | — |
| instant et voie d'injection d'une ambulance | `inject_t`, `inject_lane` (`-I`) | paramètre | pas, — |
| classe du véhicule | `cls` | paramètre du véhicule | — |
| rayon de cession r = v_max | `YIELD_RADIUS` | paramètre | cellule |
| voie | portée par la cellule | état | — |
| véhicule rangé, ambulance cédée | `displaced`, `yield_to` | état | —, id |
| temps de parcours de l'ambulance (entrée → sortie) | `mesure_ambulance` | observable | pas |

## Tâche 10 : piétons et politiques

| Symbole / nom | Sens | Classe | Unité |
|---|---|---|---|
| β (`beta`) | probabilité d'arrivée piétonne par flux et par pas | paramètre | — |
| τ_p (`tau_p`) | durée d'occupation d'une moitié de passage | paramètre | pas |
| Q_p (`q_p`) | file piétonne maximale par flux | paramètre | piéton |
| ε, H (`tol_eps`, `tol_horizon`) | seuil de risque et horizon de la version tolérante | paramètre | —, pas |
| M_p, M_e, ℓ_max | quotas et seuil d'anti-famine | paramètre | piéton, pas, rabattement |
| `half`, `wave`, `queue` (par flux) | moitié occupée, piétons engagés, en attente | état | —, piéton |
| `missed`, `entry_wait` | rabattements manqués, attente à la ligne d'entrée | état | —, pas |
| `ring_int`, `ring_ext` | véhicules sur chaque voie d'anneau | observable | véhicule |

Entrée au giratoire (audit de la tâche 10, α = 1, p = 0, priorité à l'anneau) : débit
≈ 1,3 sortie/pas et anneau peu occupé. Cause : R24 exige v_max + 1 = 6 cellules libres de la
voie extérieure, y compris des véhicules qui vont sortir ; ce n'est pas un défaut du code.

