# Tâche 9 — Mode continu (`-T 0`), commandes en direct SE, diagnostic giratoire et dashboard `visu`

> Fiche d'exécution pour l'agent de code (Lot 1 — dense, conçu pour rendre les tests principalement visuels et interactifs).
> **Prérequis** : Tâche 8 commitée (`make check` vert, `journal.md`, `SPEC.md`, `ETAT.md` synchronisés sur `R79`).

## 0. Règles strictes et conventions pédagogiques

1. **Sources de vérité** : lire le bandeau `ETAT.md` + `SPEC.md` + `journal.md` avant toute modification. Hiérarchie : `docs/journal_rapport.md (en vigueur)` > `journal.md` > `SPEC.md` > cette fiche.
2. **Code facile à relire et à défendre en soutenance** :
   - En-tête court (3–5 lignes) en haut de chaque nouveau `.c` / `.h` : rôle du module, décisions `Rxx`/`Dxx`, invariants garantis.
   - Commentaires utiles uniquement (préconditions, formules du rapport, pièges SE évités) — pas de paraphrase ligne par ligne.
   - Bandeau normalisé `[CODE CRITIQUE SE : ...]` (*problème, mécanisme, invariant garanti, paramètre clé*) devant chaque nouvelle primitive SE, et mise à jour de `docs/code_critique.md`.
   - Constantes documentées dans `include/config.h`.
3. **C11 strict (`D39`)**, `-Wall -Wextra -Werror -pedantic -std=c11`, `sim` ≡ `sim_proc` bit à bit (`D28`).
4. **Isolation graphique stricte** : aucun `#include <raylib.h>` hors de `visu/render/` et `visu/main.c`. `visu/source.c` et `visu/timeline.c` restent 100 % sans raylib.
5. **Non-régression absolue** : mode CLI fixe (`-T > 0`, sans commande live) strictement identique bit à bit aux tâches 6–8 sur route 1 voie, route 2 voies et giratoire.
6. **Aucun commit automatique ni `git push`.**

---

## 1. Chantier SE (moteur, IPC, diagnostic)

### 1.1 Diagnostic et cohérence du giratoire (avant tout habillage)
- **Diagnostic du gel observé** (`sorties = 256` figé avec 8 files entrantes pleines et anneau presque vide) :
  - Reproduire en mode headless avec `--giratoire --temoin -a 0.7 -q 20 -T 500 -s 1` (et avec `--priorite-anneau 1`).
  - Identifier la cause exacte (interblocage sur case d'accès, règle d'entrée/sortie trop restrictive, ou effet de la priorité) ; corriger **uniquement** s'il s'agit d'un vrai bug par rapport à `SPEC.md` / `R24` / `R25` / `R60` / `R65`. Sinon, documenter la cause en 3 lignes dans `BUGS.md` / le résumé final.
- **Cohérence CLI (`src/io/cli.c`)** :
  - Aligner l'aide `-h` et `makefile` sur `--sortie attente|tour` (accepter `tour_de_plus` comme alias de `tour` pour ne pas casser les scripts existants).
  - Vérifier et clarifier dans `-h` si `-a` tire par branche ou par file (ne pas changer le comportement mathématique sans signaler).

### 1.2 Mode continu `-T 0`
- Autoriser `-T 0` pour une simulation sans limite de pas (s'arrête proprement sur `SIGINT`, fermeture de `visu`, ou bouton **Arrêter** / commande live `STOP`).
- Garde-fou disque : lorsque `-T 0` est utilisé avec `-g`, ne pas générer un `trace.csv` illimité par défaut (écrire uniquement le résumé final ou activer un mode sans trace CSV volumineuse, sauf option explicite).
- Vérifier que `visu/timeline.c` conserve bien son tampon borné `M_obs = 1000` (déjà validé par `tests/source_directe.sh`).

### 1.3 Tube de commande `visu → parent` non bloquant (`--cmd-fd M`)
- Créer un petit module propre `include/obs/cmdbus.h` + `src/obs/cmdbus.c` (balisé `[CODE CRITIQUE SE : Canal de commande asynchrone visu → parent — R65, D26]`).
- Lors de `sim` / `sim_proc -g visu/visu`, le parent crée un `pipe()` dédié, passe `--cmd-fd M` à `visu`, met son extrémité en `O_NONBLOCK`, et ferme l'autre extrémité (les processus véhicules n'ont **aucun** accès à ce tube).
- Format de message binaire fixe (petite `struct` compacte `CmdMsg`) :
  - `CMD_SET_ALPHA` (`double` dans `[0, 1]`)
  - `CMD_SET_P` (`double` dans `[0, 1]`)
  - `CMD_SET_GAMMA` (`double` dans `[0, 1]`, route 2 voies)
  - `CMD_SET_QMAX` (`int` borné) — si `Q_max` baisse, refuser les nouvelles arrivées tant que la file dépasse le seuil, sans supprimer les véhicules déjà en attente.
  - `CMD_SET_PRIORITE_ANNEAU` (`0|1`), `CMD_SET_SORTIE` (`attente|tour`), `CMD_SET_RABATTEMENT` (`0|1`) (giratoire).
  - `CMD_STOP` (arrêt propre).
- **Point de lecture strict** : seul le **parent** dépile toutes les commandes disponibles **en début de pas `t`**, avant de lancer la phase des fils. Les paramètres structurels (`n`, `N`, `L`, `k`) ne sont **pas** modifiables à chaud.
- **Reproductibilité** : chaque commande reçue est appliquée de façon déterministe à l'instant `t` et enregistrée dans un petit log si utile, sans jamais perturber le mode CLI sans commande.

### 1.4 En-tête de paramètres actifs dans l'observation
- Étendre proprement les métadonnées transmises dans `obsbus` / `ObsFrame` (ou un bloc de paramètres en tête de trame, en mettant à jour `OBS_VERSION` si nécessaire et `tools/obs_dump.c` + `tests/test_observ.c`) pour exposer en continu à `visu` :
  - `alpha`, `p`, `gamma`, `q_max`, `priorite_anneau`, `sortie_mode`, `rabattement`, `temoin`.

---

## 2. Chantier Visu (`visu/render/` principalement)

### 2.1 Correctifs et habillage sobre « produit final »
- **Giratoire** :
  - Redresser parfaitement les 4 branches (horizontales / verticales, corriger le décalage d'angle actuel).
  - Chaussée gris foncé sobre, marquage de voies net (pointillés blancs entre voie extérieure et intérieure), flèches discrètes de sens de circulation, îlot central propre.
- **Route droite `-k 2`** :
  - Corriger le chevauchement de `case 0 →` sous la cellule `0`.
  - Afficher des repères par voie (`voie 0`, `voie 1`, indices `0 .. L-1` au lieu de `case 119`).
- **Ambulance** :
  - Couleur immédiatement distincte (ex. rouge vif / croix ou liseré blanc contrasté) sur route 2 voies et dans toute topologie où `VEH_CLASS_AMBULANCE` est présent.

### 2.2 Dashboard compact repliable (afficher + piloter à chaud)
- Panneau latéral droit compact (avec bouton **Replier / Déplier**, touche `D`) :
  - **Lecture seule (toujours visible en en-tête compact)** : mode actif (`témoin` / `protégé`), débit sorties glissant, taux de perte, occupation anneau (`%`), véhicules à l'arrêt.
  - **Réglages en direct** (actifs uniquement en mode `-g` avec `--cmd-fd`, envoyés via `cmdbus`) :
    - curseurs / boutons `-` `+` pour `α`, `p`, `Q_max` (et `γ` en route `-k 2`) ;
    - boutons bascule (`ON/OFF`) pour `priorite_anneau`, `sortie` (`attente`/`tour`), `rabattement`.
  - **Rappel clair** des paramètres structurels non modifiables à chaud (`n=4, N=40, L=20`).

### 2.3 Tiroir de graphes temps réel
- Bouton **Graphes** (touche `H`) ouvrant/fermant un bandeau inférieur ou panneau compact superposable, calculé uniquement à partir de l'historique déjà stocké par `visu/timeline.c` (zéro recalcul côté moteur) :
  - Débit de sorties (véhicules / pas sur fenêtre glissante).
  - Occupation de l'anneau (ou de la route) en %.
  - File d'attente totale et pertes cumulées.
  - Vitesse moyenne des véhicules présents.

---

## 3. Tests, démo et critères de fin

1. **Test `tests/test_cmdbus.c`** : envoi/réception non bloquante, bornage des valeurs, application déterministe en début de pas, `sim` ≡ `sim_proc` quand aucune commande n'est envoyée.
2. **Test `-T 0`** : lancement bref en continu puis arrêt propre (`SIGTERM`/`SIGINT` ou `CMD_STOP`), 0 processus orphelin.
3. **Cibles `makefile`** :
   - `make check-tache9` (inclut `test_cmdbus`, `test_giratoire`, `test_visu`, `test_observ`).
   - `make demo-live` (lance `sim_proc --giratoire -T 0 -a 0.3 -g visu/visu`, prêt pour tester et manipuler à chaud).
   - `make demo-route2-amb` (lance `sim_proc -k 2 -L 60 -a 1 -i 5 -p 0.3 -I 100:1 -T 0 -g visu/visu` pour voir l'ambulance colorée et les libellés corrigés).
4. **Non-régression complète** :
   - `make check` dans les 3 modes (`normal`, `verifs`, `debug`)
   - `make visu` compile sans erreur ni avertissement.

## 4. Livrable attendu

1. Résumé en 15 lignes max : cause exacte du `sorties = 256` figé, fichiers créés/modifiés, statut des tests, et commandes exactes (`make demo-live`, `make demo-route2-amb`).
2. Aucun code recopié dans le chat.
3. Aucun commit ni push.