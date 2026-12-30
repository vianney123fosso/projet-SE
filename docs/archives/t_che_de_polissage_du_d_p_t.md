# Tâche d'exécution — Polissage du dépôt

> Fichier de pilotage ponctuel pour l'agent de code. Une fois la tâche validée et les commits effectués par Vianney, supprimer ce fichier (ou le déplacer dans `docs/archives/`) pour laisser la racine propre.

## 0. Règles strictes et interdictions

1. **Lire chaque fichier avant de le modifier.** Ne jamais supposer un nom de variable, une ligne, une option CLI ou un hash Git.
2. **Fichiers interdits à la modification :** `SPEC.md`, `journal.md`, `phase1_Route_et_Vehicules/src/*.c`, `phase1_Route_et_Vehicules/tools/obs_dump.c`, `phase1_Route_et_Vehicules/visu/*`, `phase1_Route_et_Vehicules/makefile`. Aucun changement de comportement du modèle, du protocole SE, des formats CSV ou `.obs` n'est autorisé.
3. **Aucune invention :**
   - Ne jamais inventer de métadonnées bibliographiques (auteurs, titres, pages, volumes, DOI) ; toute information absente du dépôt local reste marquée `à vérifier`.
   - Pour les hashes de commits dans `BUGS.md`, lire uniquement `git log --oneline`.
   - Ne jamais passer un chapitre du rapport hors du statut `squelette` ni rédiger de corps de texte.
   - Ne jamais passer une hypothèse `H-xx` de `proposée` à `validée`.
4. **Aucun commit automatique et aucun `git push`.** Préparer uniquement les messages de commit en fin de tâche (format `docs/methode.md`), avec la liste exacte des fichiers modifiés par bloc.
5. **S'arrêter et signaler** tout écart constaté entre le dépôt réel et une consigne ci-dessous au lieu d'improviser.

---

## Bloc 1 — Nettoyage C minimal et correction des tests shell (`phase1_Route_et_Vehicules/`)

1. **`include/proc.h` (B9)** : déplacer le commentaire décrivant `proc_place` directement au-dessus de la déclaration de `proc_place`, et ajouter un commentaire court en français au-dessus de `proc_start`. Ne changer aucune signature ni aucun type.
2. **`tests/test_proc.c` (B7)** : supprimer le test en doublon de la route pleine à `L = 500` par placement manuel ; conserver uniquement le test utilisant `START_FULL`.
3. **`tests/source_directe.sh`** :
   - **Scénario 6** : supprimer le premier `wait "$pid" 2>/dev/null` redondant avant `finir 137` afin que `finir` récupère le véritable code de sortie `137` (et non `127`).
   - **Scénario 5** : stocker `pgrep -P "$pid" -x sim_proc | tail -n 1` dans une variable et vérifier qu'elle est non vide avant d'appeler `kill -KILL` (échec explicite si vide, sur le modèle du scénario 7 de `ressource_observable.sh`).
   - **Scénario 4** : remplacer `sleep 1` par une boucle d'attente bornée vérifiant que `dernier_t` atteint `74` (échec explicite si le délai maximal expire).
4. **`tests/scenarios_visu.sh`** :
   - **Fonction `vivants`** : remplacer `ps -o stat= -g "$1"` par `ps -o pgid=,stat= | awk -v g="$1" '$1 == g && $2 !~ /^Z/ { n++ } END { print n + 0 }'` (filtre par PGID et non par SID).
   - **Scénario 5** : enregistrer le PID du sous-shell tueur `(sleep 5; kill -KILL "$(cat "$sortie/pid")") &` (`tueur=$!`), puis l'arrêter (`kill "$tueur" 2>/dev/null; wait "$tueur" 2>/dev/null || true`) dès la sortie de `bash -c`.
5. **`tests/ressource_observable.sh`** :
   - **Fonction `descripteurs`** : incrémenter un compteur `vus` uniquement après un `readlink` réussi et remplacer `[ -n "${n:-}" ]` par `[ "$vus" -gt 0 ]`.
   - **Scénario 3** : remplacer `sleep 1` par une attente bornée que `dernier_t` atteigne `74` (échec explicite au dépassement).
6. **`tests/v14_interruption.sh` (B15)** : borner l'attente après `kill -INT` avec un délai maximal (sur le modèle de `interruption_sim.sh`) ; en cas de dépassement, envoyer `KILL` au groupe de processus et faire échouer le test.
7. **`tests/interruption_sim.sh`** : vérifier `[ -s "$tmp/$nom" ]` pour `trace.csv` et `compteurs.csv`, et vérifier que `t_compteurs` est un entier non vide (`case "$t_compteurs" in ''|*[!0-9]*) ... ;; esac`) avant de le comparer à `t_trace`.
8. **`tests/echecs_fork.sh`** : isoler la commande sous `setsid` et compter les processus du groupe du test (comme `v14_interruption.sh`) au lieu d'un `pgrep -x sim_proc` global. Ne pas l'ajouter à `make check` (reste manuel, B8 / R28).
9. **`tests/consommateurs/{lent,pause10,quitte20}.sh`** : remplacer `$BIN/obs_dump` par `${BIN:-.}/obs_dump` sans modifier les arguments passés à `obs_dump`.

**Vérifications obligatoires après le Bloc 1 (exécuter et montrer intégralement) :**
- Vérifier la syntaxe de tous les scripts shell (`bash -n` pour les scripts `#!/usr/bin/env bash` / `#!/bin/bash`, `sh -n` pour les scripts `#!/bin/sh`).
- `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check`
- `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check MODE=verifs`
- `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check MODE=debug`
- Si `DISPLAY` ou `WAYLAND_DISPLAY` est défini, exécuter `tests/scenarios_visu.sh` ; sinon indiquer explicitement « non exécuté (pas d'affichage) ». Ne pas exécuter `echecs_fork.sh` (indiquer « non exécuté, test manuel R28 »).

---

## Bloc 2 — Outillage Python (`outils/`)

1. **`outils/mesures_anneau.py`** : ajouter la validation stricte des arguments CLI (message d'erreur sur `stderr` et code de sortie ≠ 0, sans traceback) :
   - sous-commande `diagramme` : exiger `T > T0` (refuser `--T0 >= -T`) et `--pas-N >= 1` ;
   - sous-commande `bouchon` : exiger `-N < -L` en plus de `-N >= 4` ;
   - pour les deux sous-commandes : exiger `--graines >= 1`.
   Ne modifier aucune formule de mesure ni aucun format de sortie.
2. **`outils/requirements.txt` (B1 — conditionnel)** : uniquement si l'environnement a accès à PyPI, créer `.venv`, installer `numpy` et `matplotlib`, vérifier `.venv/bin/python -c "import matplotlib, numpy"`, et pinner les versions obtenues dans `outils/requirements.txt`. Si hors ligne, ne rien modifier et laisser B1 `ouvert`.

**Vérifications obligatoires après le Bloc 2 :**
- `python3 -m py_compile outils/mesures_anneau.py`
- Exécuter `outils/mesures_anneau.py` sur chacun des 4 cas invalides (`--T0 == -T`, `--pas-N 0`, `bouchon -L 10 -N 10`, `--graines 0`) et vérifier un code de retour ≠ 0 sans traceback Python.

---

## Bloc 3 — Documentation technique, fiches de tâches et registres (hors `SPEC.md` et `journal.md`)

1. **`docs/notations.md` (B6, R12)** :
   - Sur la ligne `l`, remplacer `length` par `— (l = 1, D12)`.
   - Ajouter deux lignes pour `C1` et `C2` (constantes impaires de D27).
   - Passer `ring`, `N`, `T0`, `passages` de `D29 (proposée)` à `D29`, et `start` de `D29 (proposée)` à `D30`.
   - Inspecter `phase1_Route_et_Vehicules/include/*.h` et aligner la colonne « Nom dans le code » sur les identifiants C réels (remplacer les anciens noms français comme `ecart`, `file`, `graine`, `tirage`, `arrivees`, `entrees`, `sorties`, `perdues`, `ROAD_LENGTH`, `V_MAX` uniquement par les noms vérifiés dans les `.h`).
2. **`docs/correspondance-se.md`** :
   - Remplacer `décision B (11/12)` par `D31`, `D29 (proposée)` par `D29`.
   - Ajouter `D37` sur la ligne *Pause, arrêt*.
   - Sur la ligne *Affichage*, mentionner `waitid(WEXITED | WNOWAIT)` suivi de `waitpid` (B18).
3. **`docs/hypotheses.md`** :
   - Passer `H-04` de `D29 (proposée)` à `D29`.
   - Déplacer `H-04` hors de la section « Hypothèses issues de la tâche 2 » vers une nouvelle sous-section `## Hypothèse issue du mode anneau (proposée, à valider)`. Laisser tous les statuts à `proposée`.
4. **`docs/format_observation.md`** :
   - Vérifier dans `src/observ.c`, `tools/obs_dump.c`, `src/obsbus.c` et `src/output.c` avant d'écrire :
     - si `cell_count` hors de `[1, 512]` est rejeté à la lecture, l'ajouter à la liste *Sont invalides* (sinon le signaler dans le compte rendu sans modifier le code) ;
     - dans *Producteur*, mentionner la mise à jour `end_t = t` à sa position réelle dans `src/obsbus.c` ;
     - dans *Segment partagé*, mentionner la vérification `atomic_is_lock_free` et `FD_CLOEXEC` sur les fichiers ouverts du parent (B16).
5. **`docs/validation.md`** :
   - §1 : compléter la conservation du nombre de véhicules en `arrivées = entrées + file + perdues` et `entrées + placés = sorties + sur_route` (D20, R20).
   - §1 et partout dans le fichier : renommer les trois niveaux de validation `V1, V2, V3` en `N1, N2, N3` (lève la collision avec les invariants `V1`–`V4` du code).
   - §4.2 : préciser `v > 0` dans `t_h = d / v`.
   - §6 : renuméroter `Q2, Q3, Q4` en `Q1, Q2, Q3` (ou préciser que Q1 est réglé) ; remplacer les auto-renvois ambigus à `docs/validation.md` (§1, §4, §5) par « version 1 de ce document ».
6. **`docs/sources.md`** :
   - Vérifier d'abord le contenu de `docs/lectures/` (s'il existe des notes).
   - Ajouter les cinq clés citées dans `docs/validation.md` (`knospe2000`, `knospe2002`, `knospe2004`, `neubert1999`, `lee2004`) avec uniquement les éléments attestés dans le dépôt et le statut `à vérifier` pour tout champ non vérifié localement.
   - Sur `appert-santen`, indiquer `2001` et les sections `§2.1–2.3, §3.1–3.2` citées dans `docs/validation.md`, en conservant `titre exact : à vérifier` s'il n'est pas présent dans `docs/lectures/`.
7. **`docs/methode.md`** :
   - `## Commits` : lister `sim`, `sim_proc`, `obs_dump`, `visu/visu` dans les artefacts à ne pas commiter.
   - `## Reprendre seul` (étape 3) : remplacer `make && ./sim` par les trois commandes `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check` (`normal`, `verifs`, `debug`).
8. **`docs/analyse_interface.md` et `docs/brief_interface.md`** : dans le bandeau d'en-tête uniquement, remplacer `D33 à D40` par `D33 à D41`. Ne pas déplacer ces fichiers.
9. **`README.md`** :
   - Ajouter `BUGS.md`, `RISQUES.md`, `docs/analyse_interface.md` et `docs/brief_interface.md` dans l'arborescence.
   - Dans les prérequis, renvoyer à `BUGS.md` (B1) pour le `.venv` Python et à `RISQUES.md` (R33) pour LaTeX.
10. **Fiches de tâches (`phase1_Route_et_Vehicules/`)** :
    - `Tache_02_plusieurs_vehicules.md` (B5, R20, R27) : retirer « (à reporter dans `journal.md`, numéros à ajuster si besoin) » ; mentionner D32 sur D19 ; aligner les types de §3 (`uint64_t` pour `graine`, `id`, `t`, vérifiés dans `include/sim.h`) ; ajouter `-o` dans le tableau §4 ; mettre à jour V4 (§6) avec `placed` ; reporter au §7 le format réel de sortie (en-tête complété et colonne `passages`, vérifié dans `src/output.c`).
    - `Tache_03_processus.md` (B11) : au §6 (V14), remplacer la référence à `pgrep` par le comptage des processus non zombies du groupe de la simulation ; au §5, remplacer `diff` par `cmp -s` (avec `diff` en cas d'écart).
    - `Tache_05_interface.md` : supprimer les mentions obsolètes (« à revalider », « deux points restent à décider », « À venir : D41 ») puisque la version 2, D33–D41, P1(a) et P2(a) sont validés ; mettre à jour §4 (fermeture des CSV avant l'attente, `FD_CLOEXEC` / B16, `SIGTERM` depuis le gestionnaire de signal, `waitid` avec `WNOWAIT` puis `waitpid` / B18, vérification `OBS_SLOTS`) et §6 (`build/k1/$(MODE)/`).
11. **Registres de pilotage (`ETAT.md`, `RISQUES.md`, `BUGS.md`)** :
    - `ETAT.md` : supprimer « Validation de Vianney attendue » sur 2.1–2.3 ; remplacer `H-01 à H-03` par `H-01 à H-04` ; déplacer le bilan terminé de la tâche 5 de `## En cours` vers `## Fait` ; retirer le point `barlovic1998` de `## Discussions ouvertes` ; ajouter B10 au point 3 de `## Prochaine action` ; mettre à jour la date.
    - `RISQUES.md` : passer R11, R24, R27, R32 (`barlovic1998` porte déjà `cond-mat/9804170` dans `references.bib`) et R38 à `traité` ; trier les lignes par ordre numérique croissant dans chaque section **sans jamais renuméroter les IDs** (conserver le saut R28 → R30).
    - `BUGS.md` : récupérer par `git log --oneline` les hashes réels des commits pour B2, B12, B13, B16–B21 et les inscrire dans la colonne Statut ; passer B5, B6, B7, B9, B11, B14, B15 (et B1 seulement s'il a été exécuté) à `corrigé (polissage, commit à venir)`.

---

## Bloc 4 — Squelette LaTeX (`rapport/`) et configuration Claude Code (`CLAUDE.md`, `.claude/`)

1. **`rapport/preambule.tex`** :
   - Ajouter `\crefname` et `\Crefname` en français pour `regle`, `lemme`, `corollaire` et `remarque`.
   - Ajouter `\floatname{algorithm}{Algorithme}`.
   - Modifier l'environnement `hypothese` pour qu'un `\label{...}` placé dedans référence l'identifiant `#1` (ex. `H-01`) au lieu de la section englobante (via `\phantomsection` et `\def\@currentlabel{#1}` encadrés par `\makeatletter` / `\makeatother`), sans altérer le rendu `Hypothèse H-01 (Titre).`.
2. **`rapport/chapitres/`** (conserver le statut `squelette` partout) :
   - `02-cadre-notations.tex` : corriger `$\Delta$x, $\Delta$t` en `$\Delta x$, $\Delta t$` et `J = $\rho$ $\bar v$` en `$J = \rho \bar{v}$`.
   - `08-solution.tex` : remplacer « double tampon » par « barrière en deux phases (D25) et tampon circulaire borné (D34) », « tubes vers l'affichage » par « segment partagé `memfd_create` vers l'affichage (D34, D37) », et « générateur aléatoire par véhicule » par « tirage sans état fonction de (graine, id, t) (D27) » ; ajouter D23–D28, D33–D38 dans l'en-tête.
   - `01-introduction.tex`, `06-validation-modele.tex`, `09-validation-implementation.tex` : remplacer `V1, V2, V3` par `N1, N2, N3` ; dans `09-validation-implementation.tex`, remplacer `V2-1 à V2-4` par les invariants `V1`–`V4` et `V11`–`V14` (équivalence D28 et tests de processus).
   - `10-limites.tex`, `A-preuves.tex`, `B-registres.tex` : ajouter un `\afaire{...}` dans chaque section vide (en citant la dépendance Linux R43 dans `10-limites.tex` §2).
3. **`rapport/references.bib`** : ne rien inventer. Ajouter uniquement un commentaire listant les six clés citées dans `docs/sources.md` / `docs/validation.md` restant à compléter après vérification (`appert-santen`, `knospe2000`, `knospe2002`, `knospe2004`, `neubert1999`, `lee2004`).
4. **Configuration `.claude/` et `CLAUDE.md`** :
   - `.claude/skills/fin-session/SKILL.md` (B14) : remplacer l'étape 1 par les trois commandes `make check` de `.claude/rules/code.md` (avec `-C phase1_Route_et_Vehicules`), ajouter la mise à jour de `BUGS.md` à l'étape 2, et aligner l'étape 5 sur `CLAUDE.md` (« Vianney commite, ou Claude sur son ordre explicite »).
   - `.claude/agents/relecteur.md` : ajouter `docs/correspondance-se.md` et `docs/validation.md` dans la liste des fichiers à lire en premier.
   - `.claude/settings.json` : dans `allow`, remplacer `"Bash(./sim)"` par `"Bash(./sim)"`, `"Bash(./sim *)"`, `"Bash(./sim_proc)"`, `"Bash(./sim_proc *)"`, `"Bash(./obs_dump)"`, `"Bash(./obs_dump *)"`, et ajouter `"Bash(.venv/bin/python outils/*)"` ; dans `deny`, ajouter `"Bash(rm -fr *)"`.
   - `CLAUDE.md` : ajouter `BUGS.md` et `RISQUES.md` dans `## Où se trouve quoi`, et `BUGS.md` dans `## Fin de tâche`.
   - `.claude/rules/code.md` : ajouter `-C phase1_Route_et_Vehicules` aux trois commandes `make check`, et rappeler `make -C phase1_Route_et_Vehicules visu` quand `visu/` est touché.
   - `.claude/rules/rapport.md` : mentionner le repli Overleaf si `latexmk` est absent en local (R33).

**Vérifications obligatoires après les Blocs 3 et 4 :**
- `grep -rn "REVUE_CODE_2026-12-12\|CONSIGNES_TACHE5" .` : aucun renvoi sans `docs/archives/` ne doit subsister hors `journal.md`.
- `python3 -m json.tool .claude/settings.json > /dev/null` : JSON valide.
- Si `latexmk` est installé, lancer `make -C rapport` et reporter erreurs/avertissements ; sinon déclarer « non compilé (LaTeX absent, R33) ».
- Vérifier `git status` : aucun binaire (`sim`, `sim_proc`, `obs_dump`, `visu/visu`), aucun `build/`, `*.o`, ni fichier temporaire non suivi à la racine ou dans `donnees/`.

---

## Bloc 5 — Propositions soumises à l'accord de Vianney (NE PAS ÉDITER ces fichiers)

Fournir dans le compte rendu final les textes exacts prêts à copier :
1. **`SPEC.md` (B3)** : proposition d'ajout pour D29 (anneau), D30 (configurations de départ), D31 (panne d'un véhicule, code 1), D32 et `id_i` (§5.1), conclusion `v_i(t+1) ≤ vmax` (§5.4), et date de mise à jour.
2. **`journal.md` (B4 + compléments)** : correction « R3 en option (a) » → D31 ; ajout du préfixe `docs/archives/` devant `REVUE_CODE_2026-12-12.md` ; entrée de séance 12–13/12 (D41, G0–G4, revue B16–B21) ; case Tâche 5 dans `## Progression`.
3. **Arbitrage B10 (`src/cli.c` vs `journal.md` D29)** : présenter les deux options sur `-N` en anneau (préciser D29 pour `-N` requis seulement avec `aleatoire`/`bouchon`, ou aligner `src/cli.c`).

---

## Livrable attendu en fin d'exécution

1. Sorties exactes des commandes exécutées (et liste explicite de ce qui n'a pas été exécuté).
2. Liste des éventuels écarts découverts dans le code réel (ex. contrôle de `cell_count` dans `observ.c`/`obs_dump.c`).
3. Propositions du Bloc 5 pour `SPEC.md`, `journal.md` et B10.
4. `git status` et propositions de 4 messages de commit (un par bloc 1 à 4) au format `docs/methode.md`, avec les fichiers listés un par un.