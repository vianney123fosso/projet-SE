# Tâche 11 — Verrouillage SE, états d'attente `obsbus` et campagne de mesures `S1–S6`

> Fiche d'exécution pour l'agent de code (chantier 100 % SE & mesures — aucune retouche graphique Raylib).
> **Objectif** : figer définitivement le moteur SE et sécuriser toutes les données CSV du rapport (`R77`, `R79`) avant de passer à la refonte visuelle réaliste (Tâche 12).
> **Prérequis** : Tâche 10 commitée (`make check` vert, piétons et politiques `G1+G2`, `tol`, `AF`, `C3` validés).

## 0. Règles strictes et économie de tokens

1. **Sources de vérité** : lire uniquement les sections utiles de `SPEC.md` / `ETAT.md` / `journal.md` (selon `CLAUDE.md`) et les fichiers strictement nécessaires (`include/config.h`, `include/modele/sim.h`, `include/obs/{observ.h,cmdbus.h}`, `src/io/cli.c`, `src/obs/{observ.c,cmdbus.c}`, `src/modele/{sim.c,giratoire.c,pietons.c}`, `tools/obs_dump.c`, `tests/test_observ.c`, `makefile`).
2. **Ne pas lire** `rapport/`, `donnees/`, `essais/`, `docs/archives/`, `visu/raylib/` ni `docs/journal_rapport.md` en entier.
3. **Ne pas modifier `visu/render/`** (hormis l'adaptation minimale de compilation si un champ `obsbus` change) — le visuel réaliste à sprites PNG est réservé à la Tâche 12.
4. **Conventions pédagogiques** : en-têtes courts (3–5 lignes), commentaires utiles liés aux `Rxx`, bandeaux `[CODE CRITIQUE SE : ...]` sur toute primitive SE touchée, et mise à jour finale de `docs/code_critique.md`.
5. **C11 strict (`D39`)**, `-Wall -Wextra -Werror -pedantic -std=c11`, `sim` ≡ `sim_proc` bit à bit (`D28`).
6. **Aucun commit automatique ni `git push`.**

---

## 1. Verrouillage SE (derniers correctifs avant gel du moteur)

### 1.1 Exclusion mutuelle `garantie` vs `tolerante`
- **`src/io/cli.c`** : refuser `--garantie 1 --tolerante 1` simultanément avec un message d'erreur explicite.
- **`src/obs/cmdbus.c`** : activer `CMD_SET_GARANTIE` coupe automatiquement `params->tolerant` (et inversement).
- **`src/modele/sim.c`** (`params_check`) : ajouter `assert(!(params->guarantee && params->tolerant));`.

### 1.2 Compteur d'attente et état dynamique par véhicule dans `obsbus`
*(Prépare le moteur une fois pour toutes pour la Tâche 12, sans toucher au rendu maintenant.)*
- Ajouter un compteur `wait_steps` par véhicule (`Vehicle`) : incrémenté à chaque pas où `v == 0`, remis à `0` dès `v > 0`.
- Exposer de façon compacte dans `ObsFrame` / `obsbus` (mettre à jour `OBS_VERSION` si nécessaire, ainsi que `tools/obs_dump.c` et `tests/test_observ.c`) :
  - l'état dynamique par véhicule : `VEH_ST_FLUID` (`v >= 2`), `VEH_ST_SLOW` (`v == 1` ou `v == 0` depuis `< 10` pas), `VEH_ST_FAMINE` (`v == 0` depuis `>= 10` pas), `VEH_ST_DEADLOCK` (anneau bloqué `40/40` à vitesse nulle) ;
  - vérifier la non-régression totale de `visu/source.c` et `visu/timeline.c` (sans `#include <raylib.h>`).

### 1.3 Vérification d'équivalence et non-régression
- Ajouter un test vérifiant le refus de `--garantie 1 --tolerante 1` (CLI et `cmdbus`) et l'équivalence `sim` ≡ `sim_proc` avec piétons (`-b 0.2`) + `G1+G2` + `AF`.
- Vérifier que `docs/code_critique.md` recense bien toutes les primitives SE (`proc.c`, `conflit.c`, `obsbus.c`, `cmdbus.c`, `pietons.c`).

---

## 2. Campagne de mesures reproductible `S1–S6` (`R77`, `R79`)

Créer un script propre et reproductible `scripts/campagne_mesures.sh` (ou binaire/cible `make mesures`) exécutant les scénarios du rapport en mode CLI fixe (`sim` ou `sim_proc` selon le scénario, protocole **`R77` : `500` pas de chauffe `-w 500` + `5000` pas de mesure `-T 5500`**, multi-graines `-s 1..30`, avec option `--rapide` à 5 graines pour validation rapide) et exportant des CSV propres dans `donnees/campagne/` :

1. **`S1` — Route 1 voie / diagramme fondamental** (`-A` anneau et route ouverte, variation densité / `α` et `p`).
2. **`S2` — Route 2 voies & ambulance (`-k 2`)** : temps de parcours et impact de la priorité (`-P 0` vs `-P 1`), réutilisation/export de `mesure_ambulance`.
3. **`S3` — Giratoire témoin vs protections sans piétons** (`-b 0`, balayage `α ∈ {0.1, 0.2, 0.3, 0.4, 0.6, 0.8, 1.0}`) : `--temoin`, `--priorite-anneau 1`, `--sortie tour --rabattement 1`, `--garantie 1`.
4. **`S4` — Giratoire avec piétons (`-b > 0`)** : `--temoin` vs `--garantie 1 --antifamine 1` vs `--tolerante 1 --antifamine 1` vs `+ --regle-c3 1`.
5. **`S5` — Comparaison `G1+G2` vs Tolérante `(ε, H)`** : débit, taux de perte, occurrences de blocage et temps d'attente.
6. **`S6` — Surcoût SE (`sim` vs `sim_proc`)** : temps d'exécution réel, `echecs_fork = 0`, validation `sim` ≡ `sim_proc`.

- Produire un fichier récapitulatif `donnees/campagne/resume_campagne.csv` (moyenne et écart-type par scénario/configuration) directement exploitable pour les tableaux et courbes du rapport.
- Ajouter dans `makefile` :
  - `make check-tache11` (tests exclusion mutuelle, `obsbus`, `sim` ≡ `sim_proc`, exécution `--rapide` de la campagne).
  - `make campagne` (lance la campagne complète 30 graines `R77`).

---

## 3. Critères de fin et livrable

1. `make check` vert dans les 3 modes (`normal`, `verifs`, `debug`), `make check-tache11` vert, `make visu` compile sans erreur ni avertissement.
2. Campagne `--rapide` exécutée avec succès et `donnees/campagne/resume_campagne.csv` vérifié non vide.
3. Résumé en 15 lignes max : fichiers créés/modifiés, statut des tests, commande `make campagne` et principaux chiffres observés sur le run rapide.
4. Aucun code recopié dans le chat, aucun commit ni push.