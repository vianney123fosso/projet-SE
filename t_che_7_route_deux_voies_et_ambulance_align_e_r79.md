# Tâche 7 — Route à deux voies, ambulance et arbitrage SE (alignée `R79`)

> Fiche d'exécution pour l'agent de code.
> **Prérequis** : Tâche 6 commitée sur `tache-06` **et** synchronisation documentaire (Prompt A) effectuée (`docs/journal_rapport.md`, `journal.md`, `SPEC.md`, `ETAT.md`, `CLAUDE.md` à jour sur `R79`).

## 0. Règles strictes et interdictions

1. **Sources de vérité** : lire le bandeau `ETAT.md` + `SPEC.md` + `journal.md` avant toute modification. En cas de contradiction : `docs/journal_rapport.md (en vigueur)` > `journal.md` > `SPEC.md` > cette fiche.
2. **Ne jamais implémenter un point `[NON FIGÉ]`** sans validation explicite de Vianney.
3. **Conformité stricte au rapport** :
   * **R42** : **pas de dépassement spontané** sur la route. Un véhicule ne change de voie que pour céder le passage à une ambulance.
   * **R31 / R51 / R64** : deux classes (ordinaire / ambulance), même `v_max`, classe = paramètre du véhicule (pas une variable d'état).
   * **R57 / R65** : le parent reste **seul écrivain et arbitre** (`D26`) ; ordre de départage : *ambulance > héritier > plus avancé > plus petit `id`*.
4. **C11 strict (`D39`)**, mise à jour synchrone (`D13`), tirages aléatoires sans état (`D27`), équivalence bit-à-bit `sim` ≡ `sim_proc` (`D28`), paramètres fixés au lancement (`D37`).
5. **Non-régression 1 voie** : avec `-k 1` (défaut), `trace.csv`, `compteurs.csv` et le comportement restent **identiques bit pour bit** à la Tâche 6.
6. **Isolation graphique et sobriété** : aucun `#include <raylib.h>` hors de `visu/render/` et `visu/main.c`. **Zéro retouche esthétique** dans `visu/` : vérifier uniquement que `make visu` compile.
7. **Aucun commit automatique ni `git push`.**

---

## 1. Paramètres de référence `R77` (`include/config.h`)

Centraliser / aligner les valeurs par défaut (sans casser les options explicites des tests existants) :
* `DX_METERS = 7.5`, `DT_SECONDS = 1.0`, `V_MAX_DEFAULT = 5`
* `RING_BRANCHES_DEFAULT = 4`, `RING_CELLS_DEFAULT = 40` ($s = 10$), `BRANCH_LEN_IN = 20`, `BRANCH_LEN_OUT = 20`, `CROSSWALK_DELTA = 1`
* `P_BRAKE_DEFAULT = 0.2`, `GAMMA_AMB_DEFAULT = 0.02`
* `PED_WAVE_STEPS = 3` ($\tau_p$), `PED_QUEUE_MAX = 20` ($Q_p$), `PED_QUOTA_MP = 5` ($M_p$), `ENTRY_TOKEN_ME = 10` ($M_e$), `INNER_LANE_LMAX = 1` ($\ell_{\max}$), `TOL_HORIZON_H = 3` ($H$)
* Campagne de mesure : `500` pas de chauffe + `5000` pas de mesure, `30` graines.

---

## 2. Ordre d'implémentation en 6 étapes (chacune testée avant la suivante)

### Lot 1 — Étapes 1 et 2

#### Étape 1 : État et grille à 2 voies **sans changement de voie**
* Option CLI `-k <1|2>` (défaut `1`, alias `--voies`), bornée par `k * L <= MAX_CELLS = 1024`.
* Deux voies parallèles de même sens (`H10` renuméroté selon `R48`) : voie `0` (droite) et voie `1` (gauche), reliées via `Cell.left` / `Cell.right`.
* Une file d'attente bornée (`Q_max`) par voie en route ouverte, avec tirage d'arrivée Bernoulli($\alpha$) indépendant et reproductible (`D27`).
* En mode anneau (`-A -k 2`), les deux voies bouclent indépendamment modulo `L`.
* **Sortie `trace.csv`** :
  * `-k 1` : strictement inchangée ;
  * `-k 2` : ajouter la colonne `lane` (adapter les tests/outils qui lisent la trace en 2 voies).

#### Étape 2 : Classe ambulance seule (sans demande de céder encore)
* Paramètre de classe `VehicleClass` (`VEH_CLASS_NORMAL = 0`, `VEH_CLASS_AMBULANCE = 1`), même `v_max` (`R51`).
* Arrivée par probabilité `γ` (`R64`) sur un **canal aléatoire sans état distinct** du canal de freinage `p` (`D27`).
* Option CLI d'injection à instant/voie fixés pour les tests déterministes et les mesures (`R64`).
* Vérifier `sim` ≡ `sim_proc` en `-k 2` avec et sans ambulance.

---

### Lot 2 — Étapes 3 à 6

#### Étape 3 : Demande de céder obligatoire et rangement
* Tout véhicule qui voit une ambulance derrière lui dans un rayon **`r = v_max`** (`R50`, paramètre dans `config.h`) a pour but temporaire de libérer sa case (`R50`).
* **Héritage non transitif (`R63`)** : l'héritage vient de l'ambulance seule.
* **Aléa (`R55`)** : seule la *décision de céder* est sans aléa ; le véhicule conserve sa probabilité de freinage `p`.
* **Changement de voie (`R53`, `R55`, `R62`)** :
  * le changement de voie fait avancer en diagonale : $v' = \min(v + 1, v_{\max}, g, g')$ ;
  * si $g = 0$, décalage latéral sur place sans avancer (`R62`).
* **Véhicule rangé (`R56`)** : limité à $v_{\max} - 1$ tant que l'ambulance ne l'a pas dépassé.

#### Étape 4 : Arbitrage de case voisine (`include/se/conflit.h`, `src/se/conflit.c`)
* Baliser avec `[CODE CRITIQUE SE : Arbitrage de cellule cible — D25, D26, R57, R65]`.
* L'arbitrage accepte n'importe quelle cellule cible `target_cell` et une liste de demandes concurrentes (`vehicle_id`, `target_cell`, `progress`, `veh_class`, `is_heir`).
* **Ordre strict (`R57` + `R65`)** :
  1. `VEH_CLASS_AMBULANCE` ;
  2. véhicule héritier de priorité (`is_heir == 1`) ;
  3. `progress` le plus avancé ;
  4. `vehicle_id` le plus petit (déterminisme absolu).
* Mettre à jour `docs/code_critique.md`.

#### Étape 5 : Retour prioritaire sur la voie d'origine (`R52`, `R57`)
* Une fois l'ambulance dépassée et la case voisine libre à $t$, le véhicule rangé revient sur sa voie d'origine en conservant son héritage de priorité.
* L'héritage est éteint dès le retour effectué.

#### Étape 6 : Mesure de l'ambulance
* Scénario de mesure automatisé (ou script `outils/`) comparant le temps de parcours de l'ambulance :
  1. route vide ;
  2. route chargée **sans** priorité ;
  3. route chargée **avec** priorité (selon densité et `p`).

---

## 3. Observation et affichage (minimal)

* Remplir dans `ObsVehicle` : `lane` (`0` ou `1`), `flags` (`OBS_VEH_BRAKING`, et un bit dédié ambulance / cession si prévu dans `observ.h`).
* Mettre à jour `tools/obs_dump.c` pour afficher `lane` lorsque `topo.lanes > 1`.
* **Ne pas investir de temps dans les styles graphiques** : vérifier uniquement que `make visu` compile sans erreur et que `test_visu` passe.

---

## 4. Tests et critères de fin

1. **Non-régression 1 voie** : `-k 1` identique bit pour bit à la Tâche 6.
2. **Test unitaire isolé `tests/test_conflit.c`** : conflits synthétiques vérifiant l'ordre *ambulance > héritier > plus avancé > plus petit `id`*, et un seul gagnant par `target_cell`.
3. **Tests 2 voies + ambulance (`tests/test_deux_voies.c`)** :
   * invariants `V1` (aucune collision), `V3` (bornes `v`, `lane`), `V4` (conservation exacte sur les 2 files et voies) ;
   * colonne `lane` présente en `-k 2`, absente en `-k 1` ;
   * scénario déterministe complet : ambulance derrière un véhicule ordinaire $\to$ demande de céder $\to$ rangement (limité à `v_max - 1`) $\to$ dépassement $\to$ retour prioritaire.
4. **Équivalence multiprocessus (`D28`)** : `sim` ≡ `sim_proc` en `-k 2` avec et sans ambulance.
5. **Cible rapide** : `make check-tache7`.
6. **Régression complète** :
   * `make clean && make check`
   * `make clean && make check MODE=verifs`
   * `make clean && make check MODE=debug`
   * `make visu`

## 5. Livrable attendu

1. Résumé en 10 lignes max (fichiers modifiés, statut des tests, écarts/blocages éventuels).
2. Aucun code recopié dans le chat.
3. `git status` (sans `raylib`) et proposition de message de commit (sans commiter).