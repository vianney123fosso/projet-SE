# Tâche 10 — Piétons, garanties `G1 + G2`, tolérante `(ε, H)`, anti-famine et `visu` présentation

> Fiche d'exécution pour l'agent de code (Lot 2 — chantiers SE et `visu` strictement séparés).
> **Prérequis** : Tâche 9 commitée (`make check` vert, `-T 0` et `cmdbus` fonctionnels, `journal.md` / `SPEC.md` / `ETAT.md` synchronisés sur `R79`).

## 0. Règles strictes et conventions pédagogiques

1. **Sources de vérité** : lire le bandeau `ETAT.md` + `SPEC.md` + `journal.md` avant toute modification. Hiérarchie : `docs/journal_rapport.md (en vigueur)` > `journal.md` > `SPEC.md` > cette fiche.
2. **Code facile à relire et à défendre en soutenance** :
   - En-tête court (3–5 lignes) en haut de chaque nouveau `.c` / `.h` : rôle du module, décisions `Rxx`/`Dxx`, invariants garantis.
   - Commentaires utiles uniquement (préconditions, formules du rapport, pièges SE évités) — jamais de paraphrase ligne par ligne.
   - Bandeau normalisé `[CODE CRITIQUE SE : ...]` (*problème, mécanisme, invariant garanti, paramètre clé*) devant chaque nouvelle primitive SE, et mise à jour obligatoire de `docs/code_critique.md`.
   - Toutes les nouvelles constantes documentées dans `include/config.h`.
3. **C11 strict (`D39`)**, `-Wall -Wextra -Werror -pedantic -std=c11`, `sim` ≡ `sim_proc` bit à bit (`D28`).
4. **Isolation graphique stricte** : aucun `#include <raylib.h>` hors de `visu/render/` et `visu/main.c`. `visu/source.c` et `visu/timeline.c` restent 100 % sans raylib.
5. **Non-régression absolue** : route 1 voie, route 2 voies (`-k 2`), anneau (`-A`) et giratoire sans piétons / sans politique (`--temoin`) restent strictement inchangés.
6. **Aucun commit automatique ni `git push`.**

## 1. Chantier SE (audit, piétons, politiques, `cmdbus`)

### 1.1 Audit rapide de la règle d'entrée (`priorite_anneau`)
- Vérifier dans `src/modele/sim.c` pourquoi, à `α = 1`, `p = 0`, `priorite_anneau = 1`, l'anneau reste à `10–14 %` d'occupation alors que les 8 files entrantes saturent (`débit ≈ 1,26–1,29` sortie/pas).
- Corriger **uniquement** s'il s'agit d'un bug manifeste (ex. blocage de l'entrée droite à cause d'une cellule intérieure ou distance de sécurité trop large). Sinon, documenter la cause en 3 lignes dans le résumé final et dans `docs/notations.md` / `BUGS.md`.

### 1.2 Piétons (`2n` flux indépendants, `R20`, `R29`, `R46`, `R61`, `R65`, `R66`)
- Ajouter les **8 passages piétons `P_k`** (2 par branche : entrée et sortie) à distance `δ` de l'anneau (`R20`).
- **Modèle SE** : `2n` processus de flux piétons dans `sim_proc` (`R61`), le **parent** reste seul écrivain et arbitre (`R65`). Bandeaux `[CODE CRITIQUE SE : ...]` obligatoires.
- Paramètres dans `include/config.h` et CLI (`R77`) : probabilité d'arrivée `β` (par défaut `0` en mode témoin sans piétons, configurable), temps de traversée `τ_p`, file d'attente piétonne par passage `Q_p`.
- **Règles de sécurité** :
  - Priorité au piéton engagé (`R29`) : aucun véhicule ne franchit un passage `P_k` occupé.
  - Règle candidate `C3` (`R46` / `R66`) activable par interrupteur (`--regle-c3 0|1`).

### 1.3 Politiques anti-interblocage et anti-famine (`R67`, `R68`, `R70`, `R71`, `R72`)
Toutes **activables individuellement** en CLI et à chaud via `cmdbus` (sans recompiler) :
- **Politique garantie `G1 + G2` (`R70`)** (`--garantie 0|1`, interrupteur séparé possible pour `G2` : compteur d'admission **`K ≤ N − 1`** sur la voie intérieure — et/ou voie par voie — pour interdire mathématiquement le cycle `40/40` de `R69`).
- **Politique tolérante `(ε, H)` (`R71`)** (`--tolerante 0|1`, paramètres `ε` / `H` configurables dans `include/config.h` et CLI) : détection d'immobilité / blocage prolongé suivie d'une manœuvre de reprise contrôlée par le parent.
- **Anti-famine (`R72`)** (`--antifamine 0|1`) : seuils `M_p` (max piétons servis d'affilée), `M_e` (max véhicules entrants servis d'affilée / priorité anneau relâchée), `ℓ_max` (attente maximale avant priorité temporaire).

### 1.4 Extension `cmdbus` et observations
- Ajouter dans `include/obs/cmdbus.h` / `src/obs/cmdbus.c` : `CMD_SET_BETA`, `CMD_SET_GARANTIE`, `CMD_SET_TOLERANTE`, `CMD_SET_ANTIFAMINE`, `CMD_SET_REGLE_C3`.
- Exposer dans l'en-tête d'observation (`ObsFrame` / `obsbus.c`, `OBS_VERSION` mis à jour si besoin, ainsi que `tools/obs_dump.c` et `tests/test_observ.c`) :
  - occupation séparée **anneau intérieur (`int / 40`)** et **anneau extérieur (`ext / 40`)**,
  - flag de détection de cycle intérieur (`int == 40` et vitesse nulle),
  - files piétonnes totales / en traversée,
  - état exact de tous les interrupteurs actifs.

## 2. Chantier Visu (`visu/render/` principalement — prêt pour soutenance)

### 2.1 Correctifs ergonomiques issus des tests de Tâche 9
- **Largeur de fenêtre par défaut** suffisante (ex. `1440×860` ou adaptation dynamique) pour que le panneau droit (`Arrêter la simulation`, boutons `+` / `-`, valeurs) ne soit **jamais** tronqué sans maximiser.
- **Indicateurs d'en-tête sans ambiguïté** :
  - Remplacer `anneau : 50 %` par **`int : X/40 · ext : Y/40`** (avec badge rouge **`CYCLE INT`** si l'anneau intérieur est bloqué à `40/40`).
  - Remplacer le libellé générique `mode protégé` par la liste courte des gardes actives (ex. `prio`, `G2`, `tol`, `AF`, `C3`).
- **Bornes des mini-graphes (`H`)** : afficher `min`, `max` et la fenêtre temporelle exacte sur chacun des 4 graphes (`sorties / pas`, `occupation int/ext %`, `files / pertes`, `vitesse moyenne`).

### 2.2 Habillage « présentation finale » et piétons
- Dessiner proprement les **8 passages piétons `P_k`** (bandes zébrées blanches lisibles sur chaussée gris foncé), les piétons en attente sur le trottoir et en cours de traversée (contraste net, ex. orange/jaune).
- **Dashboard (`D`)** enrichi : ajout des réglages live `β` (piétons), `G1+G2`, `tolérante`, `anti-famine`, `C3`, avec compteur d'attente / file piétonne.
- Touche `F12` ou bouton discret pour capture propre (sans éléments coupés).

## 3. Tests, démo et critères de fin

1. **Test dédié `tests/test_tache10.c`** (ou `test_pietons.c` + `test_politiques.c`) :
   - Aucune collision véhicule/piéton sur `P_k` (`R29`), conservation exacte.
   - `G1 + G2` (`K ≤ N − 1`) : aucun interblocage `40/40` sur la voie intérieure même à `α = 1`, `p = 0.2` ou `0.5`, sur plusieurs graines.
   - Politique tolérante `(ε, H)` : débloque un état congestionné synthétique.
   - Anti-famine (`M_p`, `M_e`, `ℓ_max`) : borne l'attente maximale.
2. **Équivalence multiprocessus (`D28`)** : `sim` ≡ `sim_proc` avec piétons et chaque politique activée.
3. **Cibles `makefile`** :
   - `make check-tache10`
   - `make demo-soutenance` (lance `sim_proc --giratoire -T 0 --garantie 1 --priorite-anneau 1 --antifamine 1 -a 0.6 -b 0.15 -g visu/visu`).
4. **Non-régression complète** :
   - `make check` dans les 3 modes (`normal`, `verifs`, `debug`)
   - `make visu` compile sans erreur ni avertissement.

## 4. Livrable attendu

1. Résumé en 15 lignes max : résultat de l'audit `priorite_anneau`, fichiers créés/modifiés, statut des tests, et commande `make demo-soutenance`.
2. Aucun code recopié dans le chat.
3. Aucun commit ni push.