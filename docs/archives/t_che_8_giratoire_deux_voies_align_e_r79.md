# Tâche 8 — Giratoire à deux voies (socle, témoin, interrupteurs R67/R68) et correctifs visu

> Fiche d'exécution pour l'agent de code (mode économe en tokens).
> **Prérequis** : Tâche 7 commitée (`make check` vert, `journal.md`, `SPEC.md`, `ETAT.md` synchronisés sur `R79`).

## 0. Règles strictes et conventions pédagogiques

1. **Sources de vérité** : lire le bandeau `ETAT.md` + `SPEC.md` + `journal.md` avant toute modification. Hiérarchie : `docs/journal_rapport.md (en vigueur)` > `journal.md` > `SPEC.md` > cette fiche.
2. **Ne jamais implémenter un point `[NON FIGÉ]`** sans validation explicite de Vianney.
3. **Code facile à relire et à défendre en soutenance** :
   - En-tête court (3–5 lignes) en haut de chaque nouveau `.c` / `.h` : rôle du module, décisions `Rxx`/`Dxx` couvertes, invariants garantis.
   - Commentaires utiles uniquement (préconditions, formules du rapport, pièges SE évités) — jamais de paraphrase ligne par ligne.
   - Bandeau normalisé `[CODE CRITIQUE SE : ...]` (*problème, mécanisme, invariant garanti, paramètre clé*) devant chaque nouvelle fonction critique SE, et mise à jour de `docs/code_critique.md`.
   - Tous les paramètres dans `include/config.h` avec commentaire clair.
4. **C11 strict (`D39`)**, `-Wall -Wextra -Werror -pedantic -std=c11`, `sim` ≡ `sim_proc` bit à bit (`D28`).
5. **Isolation graphique** : aucun `#include <raylib.h>` hors de `visu/render/` et `visu/main.c`.
6. **Non-régression absolue** : route 1 voie, route 2 voies (`-k 2`) et anneau (`-A`) restent strictement inchangés.
7. **Aucun commit automatique ni `git push`.**

## 1. Objectifs de la tâche

1. **Deux mini-correctifs `visu/` issus de T7** :
   - Distinguer visuellement l'**ambulance** (et éventuellement un véhicule en cours de cession/héritier si le flag existe déjà dans `ObsVehicle.flags`) des voitures bleues ordinaires.
   - Sur la route droite `-k 2`, corriger le léger chevauchement de `case 0 →` sous la cellule `0` et afficher des repères de voie cohérents (`voie 0`, `voie 1`, indices `0 .. L-1` par voie au lieu de `case 119`).
2. **Géométrie du giratoire à 2 voies (`src/modele/topo_giratoire.c`)** :
   - Anneau à 2 voies dès le départ (`R18`), $N = n \cdot s$ cellules **par voie** (`R19`). Défauts `R77` : `n = 4`, `N = 40` ($s = 10$), `L_e = L_s = 20`, `δ = 1` (`R22`).
   - Chaque branche a **2 files entrantes et 2 files sortantes** (`R49`) ; raccordement `R60` : file droite → voie extérieure (`0`), file gauche → voie intérieure (`1`), **sorties par la voie extérieure uniquement**.
   - Destinations tirées uniformément parmi les $n - 1$ autres branches (`R21`, `R74`), sur un canal aléatoire sans état distinct (`D27`).
   - Voie selon destination (`R23`) : voie intérieure si la destination est à 2 branches ou plus, retour sur la voie extérieure avant la sortie.
3. **Interrupteurs configurables SE (`R67`, `R68`)** (drapeaux CLI / champs de config, `0` ou `1`, sans recompiler) :
   - **Mode témoin** (protections coupées) : entrée fluide, départage entrant/anneau géré par `src/se/conflit.c` (parent seul écrivain et arbitre, `D26`/`R65`).
   - **Interrupteur `priorite_anneau`** (`R24`) : on entre si la cellule d'entrée et les $v_{\max}$ cellules précédentes sur la voie extérieure sont libres.
   - **Option `sortie`** (`R25`) : `attente` (attendre sur l'anneau devant la sortie) vs `tour_de_plus` (refaire un tour).
   - **Interrupteur `rabattement`** (`R68`) : rabattement sur le dernier tronçon, sinon tour de plus.
4. **Hors périmètre de la Tâche 8** (ne PAS coder maintenant) :
   - Piétons (`2n` flux, `R61`/`R65`), règle `C3` (`R46`/`R66`).
   - Politiques garantie `G1 + G2` (`R70`) et tolérante `(ε, H)` (`R71`).
   - Anti-famine `M_p`, `M_e`, `ℓ_max` (`R72`).
   - Ambulance dans le giratoire (`Q23` ouvert ; `R77` impose `γ = 0` pour les scénarios `S2`–`S4`).

## 2. Tests et critères de fin

1. **Test dédié `tests/test_giratoire.c`** :
   - Géométrie valide ($n = 4$, $s = 10$, $N = 40$ par voie, $L_e = L_s = 20$, `cell_count <= MAX_CELLS`).
   - Conservation exacte des véhicules (entrées + présents = sorties + en file).
   - Aucune collision (`V1`), bornes respectées (`V3`).
   - Destinations toujours distinctes de la branche d'entrée (`R21`/`R74`).
   - Interrupteurs `priorite_anneau`, `sortie` (`attente` / `tour_de_plus`) et `rabattement` testés individuellement.
2. **Équivalence multiprocessus (`D28`)** : `sim` ≡ `sim_proc` sur giratoire (`n = 4`, témoin ET avec `priorite_anneau = 1`, plusieurs graines).
3. **Cible rapide** : `make check-tache8` dans le `makefile` (et optionnellement `make demo-tache8` lançant `sim_proc` + `visu`).
4. **Non-régression** :
   - `make check` dans les 3 modes (`normal`, `verifs`, `debug`)
   - `make visu` compile sans erreur et `test_visu` passe.

## 3. Livrable attendu

1. Résumé en 12 lignes max : fichiers créés/modifiés, statut des tests, commande exacte pour lancer le giratoire dans `visu`, et écarts éventuels.
2. Aucun code recopié dans le chat.
3. Aucun commit ni push.