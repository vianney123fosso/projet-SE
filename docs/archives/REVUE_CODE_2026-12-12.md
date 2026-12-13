# Revue du code — 12/12

Base : archive du dépôt du 12/12, c'est-à-dire le commit `1acfaa1` plus les modifications non commitées du 11/12 (réponses A à G).
Lecture : `src/`, `include/`, `tests/`, scripts, `makefile`, `outils/mesures_anneau.py`, et les registres concernés (`SPEC.md`, `journal.md`, `RISQUES.md`, `DECISIONS_A_PRENDRE.md`, `Tache_03_processus.md`).

Mise à jour du 12/12 : décisions de Vianney intégrées (§5). Tâches à faire maintenant : §3. Points notés pour plus tard : §6.

## 1. Ce qui a été lancé

Machine de revue : Linux, gcc 13.3.

| Vérification | Résultat |
|---|---|
| `make` puis `make test`, build normal | 9 tests OK |
| même chose avec `-DVERIFS` | 9 tests OK, aucune assertion |
| même chose avec ASan/UBSan et `-DVERIFS` | 9 tests OK, aucun rapport |
| `./compare_phases.sh` (suite par défaut), dans les trois builds | 14 comparaisons identiques |
| V13 route pleine : `./compare_phases.sh -L 500 -c pleine -a 1 -p 0.2 -T 5000` | identiques (437 594 lignes de trace) |
| `tests/mort_vehicule.sh`, `tests/v14_interruption.sh` | OK |
| `tests/mort_parent.sh` | ÉCHEC sur cette machine, à cause du test et non du code (voir T4) |
| Cas limites de la ligne de commande, `sim` et `sim_proc` : `-L 1 -a 1` ; `-A -L 1 -N 1` ; `-A -L 3 -N 1 -m 9` ; `-T 0` ; `-w` égal à `-T` ; `-c pleine -L 5 -a 1` ; `-A -c vide` ; `-c bouchon -N 0` | sorties identiques, aucune assertion, comportements conformes aux règles |

Non lancé : `tests/echecs_fork.sh` (il dépend de la machine, R28) et `mesures_anneau.py diagramme`.

## 2. Bilan

- **Moteur et protocole.** `sim.c` et `proc.c` appliquent `SPEC.md` §5 et les décisions D18 à D28 et D31. La mise à jour est synchrone : toutes les nouvelles vitesses sont calculées avant le premier déplacement.
- **Barrière et propriétaires.** La barrière à deux phases respecte D25, et les propriétaires des écritures respectent D26.
- **Aucun défaut trouvé dans le code C du modèle ni du protocole.**

Deux corrections sont à faire maintenant : l'outil de mesure (T3) et un test qui échoue à tort (T4). Le reste est noté dans un fichier de défauts (T5), et sera traité plus tard.

## 3. Tâches à faire maintenant

Dans l'ordre, une à la fois. Après chaque tâche qui touche au code ou aux scripts, lancer la régression dans les trois builds (normal, `-DVERIFS`, ASan/UBSan) :
- `make test` ;
- `./compare_phases.sh` ;
- `./compare_phases.sh -L 500 -c pleine -a 1 -p 0.2 -T 5000` ;
- `tests/mort_vehicule.sh`, `tests/mort_parent.sh`, `tests/v14_interruption.sh`.

Montrer les sorties.

### T1 — Consigner les décisions du 12/12 dans `journal.md`

Vianney a validé les textes ci-dessous ; l'agent les reporte tels quels.

**Lignes du tableau des décisions :**

| N° | Décision | Date | Justification | Statut |
|---|---|---|---|---|
| D29 | Mode anneau, **mode de mesure seulement** : D1 reste inchangée, la route du modèle est linéaire. Positions modulo L pour l'écart et le déplacement ; un véhicule seul a pour obstacle sa propre case (écart ≤ L − 1). N véhicules fixé, aucune arrivée ni entrée ; placement initial aléatoire (N cases tirées sans remise, k-ième tirage = `tirage(graine, UINT64_MAX, k)`), vitesse 0, ids croissants de l'aval vers l'amont ; T0 pas de mise en régime non écrits dans les fichiers ; passages comptés à la limite x = L → 0. Option `-A`, avec `-N` obligatoire et `-a`, `-i`, `-q` refusés | 11/12, validée le 12/12 | choix de Vianney (réponse E du 11/12) : mesurer la route sans les effets de l'entrée ; détails de codage (R37) validés le 12/12 | en vigueur |
| D30 | Configurations de départ, communes à `./sim` et `./sim_proc` : vide (défaut en route ouverte), pleine, aléatoire (N), bouchon (N véhicules sur les cases 0 à N − 1), toutes à l'arrêt ; ids croissants de l'aval vers l'amont. Option `-c` | 11/12, validée le 12/12 | choix de Vianney (réponses C et E du 11/12) | en vigueur |
| D31 | Panne d'un véhicule : le parent attend `fini` par `sem_timedwait` (tranches de 100 ms) ; à chaque tranche expirée, `waitpid(WNOHANG)` sur chaque véhicule. Panne = fils tué par un signal, ou code ≠ 0, ou fin alors qu'il est actif ; jamais une durée. Arrêt de tous les fils et code 1 | 11/12 | choix de Vianney (réponse B) : `SIGCHLD` n'est pas une panne et expose au réveil perdu | en vigueur |
| D32 | D19 précisée : une entrée sans emplacement libre dans la réserve est un cas impossible (la case 0 libre implique au plus L − 1 véhicules actifs) ; elle est contrôlée par `assert`, pas par un refus | 12/12 | choix de Vianney (R23) ; le journal ne réécrit pas une décision validée | en vigueur |

**Autres modifications :**
- statut de D19 : « en vigueur, précisée par D32 » ;
- D27, colonne « Justification » : remplacer « Sources des constantes : à compléter (`RISQUES.md`, R16) » par « Finaliseur : splitmix64 (`steele2014`, constantes vérifiées dans `vigna2015splitmix` et `stafford2011`, Mix13). C1, C2 : choisies par Vianney, seule propriété requise : impaires » ;
- ajouter la ligne de séance du 12/12 : revue du code, décisions D29 à D32, capacité de l'entrée reportée au giratoire (§4), corrections T3 et T4, création de `BUGS.md`.

**Dans `RISQUES.md` :**
- R37 : traité (D29 validée le 12/12) ;
- R39 : « reporté : modèle inchangé, à traiter à la conception des entrées du giratoire (voir `REVUE_CODE_2026-12-12.md` §4) ».

**Fin.** `journal.md` et `RISQUES.md` à jour ; aucun fichier de code touché.

### T2 — Mettre le travail à l'abri : commits

Environ 550 lignes modifiées dans 23 fichiers et six fichiers non suivis ne sont pas commités. Parmi eux, `outils/mesures_anneau.py` produit les chiffres de R39 : sans lui, ces chiffres ne sont pas reproductibles.

Supprimer d'abord `phase1_Route_et_Vehicules/a.txt` et `b.txt` (sorties de terminal non suivies). Puis un commit par sujet, dans cet ordre :
1. D31, détection des pannes de véhicule : `proc.c`, `proc.h`, `main_proc.c`, `tests/mort_vehicule.sh`.
2. D30, configurations de départ et V13 route pleine : `sim.c`, `sim.h`, `cli.c`, `test_proc.c`, `compare_phases.sh`.
3. D29, mode anneau : `sim.c`, `output.c`, `render.c`, `tests/test_anneau.c`, `outils/mesures_anneau.py`.
4. Registres et documentation : `journal.md`, `SPEC.md`, `ETAT.md`, `RISQUES.md`, `docs/`, `Tache_03_processus.md`, `references.bib`, `DECISIONS_A_PRENDRE.md`, `REVUE_CODE_2026-12-12.md`.

Certains fichiers (`sim.c`, `cli.c`) relèvent de plusieurs sujets. Ils sont commités au premier commit qui les concerne, et le message le dit. L'agent propose les messages ; Vianney commite.

**Fin.** `git status` propre, à part `donnees/` (ignoré).

### T3 — Débit de sortie d'un bouchon : estimateur et explication de R40

**Constat.** `mesures_anneau.py bouchon` calcule le débit par `(K − 1) / (t_K − t_1)`. À p = 0, les écarts entre passages successifs au point de mesure forment exactement le motif 1, 1, 1, 1, 2 dès le premier véhicule (vérifié sur la trace, L = 500, N = 100). Cela fait 5 passages tous les 6 pas, soit 5/6 ≈ 0,8333.
- Avec K = 50, on a 49 intervalles. Ce n'est pas un multiple de la période 5, d'où 49/58 = 0,845.
- Avec K = 51, on obtient 50/60 = 0,8333.
- L'écart vient donc des bornes de la fenêtre de mesure, et non d'un régime transitoire comme le dit R40 : il n'y a pas de transitoire à p = 0.

**À faire.**
1. Remplacer l'estimateur par la pente des moindres carrés du rang k du passage en fonction de son instant t_k, sur les K premiers passages. Bibliothèque standard seulement (`statistics`). Résultats attendus sur 10 graines :

   | p | estimateur actuel | pente des moindres carrés |
   |---|---|---|
   | 0 | 0,845 | 0,8344 |
   | 0,3 | 0,468 ± 0,029 | 0,471 ± 0,035 |
   | 0,5 | 0,307 ± 0,035 | 0,305 ± 0,033 |

2. Corriger R40 : l'écart venait de l'estimateur. À p = 0, la trace donne un débit de sortie de 5/6 = v_max/(v_max + 1). La démonstration est à écrire pour le rapport.
3. Corriger le chiffre de R39 (0,845 → 0,834). La conclusion de R39 ne change pas : à p = 0, la capacité de l'entrée (0,50) reste nettement inférieure au débit de sortie d'un bouchon (0,83).
4. Mettre à jour la docstring du script et `outils/README.md` (méthode de calcul).
5. Régénérer `donnees/anneau/bouchon_*.csv`.

**Fin.** `python3 outils/mesures_anneau.py bouchon -p 0` donne 0,834 à ±0,001 ; R39 et R40 corrigés ; message de commit proposé.

### T4 — Tests de processus : faux échec et comptage trop large

**Constat.**
- `mort_parent.sh` compte les processus restants avec `pgrep -g`, qui compte aussi les zombies. Un processus terminé reste zombie tant qu'un autre ne l'a pas récupéré par `wait`. Le parent étant mort, ce rôle revient au processus qui adopte les véhicules (souvent `init`), et il peut tarder.
- Sur la machine de revue, `PR_SET_PDEATHSIG` a bien tué les 18 véhicules (état `Z` dans `ps`), mais ils n'étaient pas encore récupérés au moment du comptage. Le test conclut ÉCHEC alors que le code est correct.
- `v14_interruption.sh` compte avec `pgrep -x sim_proc` sur toute la machine : une autre exécution de `sim_proc` en parallèle fausserait le résultat.

**À faire.**
- Dans `mort_parent.sh`, `v14_interruption.sh` et `mort_vehicule.sh`, compter seulement les processus **non zombies du groupe de la simulation testée** : `ps -o stat= -g "$pid" | grep -vc '^Z'`.
- Dans `v14_interruption.sh`, le pid de groupe est celui donné par `setsid`, comme dans les deux autres scripts.

**Fin.** Les trois scripts passent. `mort_parent.sh` échoue toujours si on retire l'appel à `prctl` (le vérifier une fois, puis remettre `prctl`). Message de commit proposé.

### T5 — Créer `BUGS.md`

Fichier à la racine, tenu par l'agent et mis à jour au fur et à mesure.

**Ce qu'il contient.** Les défauts à corriger : code, tests, outils, documentation en retard sur le code. `RISQUES.md` garde les risques et les questions ouvertes ; un défaut qui vient d'un point de `RISQUES.md` y renvoie (Rxx), sans recopier son texte.

**Format.**
- Une ligne par défaut : identifiant (B1, B2…), priorité, description courte, fichiers concernés, correction prévue, statut (`ouvert`, `corrigé` avec commit, `abandonné` avec raison).
- Classement par priorité, puis par ancienneté :
  - **P1** : bloque la tâche suivante ou fausse un résultat ;
  - **P2** : gêne la validation ou la reprise du travail ;
  - **P3** : forme, nettoyage.
- À chaque fin de tâche : ajouter les défauts trouvés, mettre à jour les statuts, signaler dans `ETAT.md` les P1 ouverts.

**Contenu initial** (points de la revue reportés, §6) :

| ID | Priorité | Défaut | Fichiers | Correction prévue |
|---|---|---|---|---|
| B1 | P1 | `matplotlib` ne se charge pas (conflit avec NumPy 2) : aucune figure ni interface graphique en Python. Bloque la tâche suivante (interface) | `outils/requirements.txt` | environnement virtuel `.venv` (déjà ignoré par git) : `python3 -m venv .venv && .venv/bin/pip install -r outils/requirements.txt` ; vérifier `import matplotlib, numpy` ; figer les versions obtenues dans `requirements.txt` |
| B2 | P2 | Pas de commande unique de régression : `make test` ne lance ni `compare_phases.sh` ni les tests shell ; V13 (deux cas) absent de la suite par défaut de `compare_phases.sh` | `makefile`, `compare_phases.sh` | ajouter les deux cas de V13 à la suite par défaut ; cible `make check` qui lance `make test`, `compare_phases.sh`, `mort_vehicule.sh`, `mort_parent.sh`, `v14_interruption.sh`, s'arrête au premier échec et le nomme ; `echecs_fork.sh` reste manuel (R28) |
| B3 | P2 | `SPEC.md` ne décrit ni l'anneau (D29), ni les configurations de départ (D30), ni la panne d'un véhicule (D31), que le code applique | `SPEC.md` | proposer le texte à Vianney |
| B4 | P3 | Ligne « Séances » de la phase 3 du journal : « R3 en option (a) », alors que D31 s'applique | `journal.md` | proposer la correction à Vianney |
| B5 | P3 | Format de sortie réel (en-tête complété, colonne `passages`) absent du §7 de la spec de la tâche 2 (R38) | `Tache_02_plusieurs_vehicules.md` | reporter le format |
| B6 | P3 | `docs/notations.md` cite encore le champ `length` (R24) | `docs/notations.md` | remplacer par « — (l = 1, D12) » |
| B7 | P3 | `test_proc.c` teste deux fois la route pleine à L = 500 (placement manuel et `START_FULL`) | `tests/test_proc.c` | garder seulement `START_FULL`, qui passe par le même chemin que `sim_proc` |
| B8 | P3 | `echecs_fork.sh` dépend de la charge de la machine (R28) | `tests/echecs_fork.sh` | reste manuel ; à revoir si le test devient nécessaire |

**Fin.** `BUGS.md` créé ; `ETAT.md` mis à jour (prochaine action : B1, prérequis de l'interface) ; message de commit proposé.

## 4. La capacité de l'entrée (R39) : modèle inchangé, question reportée au giratoire

À l'attention de l'agent : **ne pas modifier la règle d'entrée** (D20, D21). Ce point n'est pas un défaut du code et ne va pas dans `BUGS.md`.

**Le constat.** À p = 0, l'entrée laisse passer au plus un véhicule tous les deux pas (0,50), alors qu'un bouchon se vide au rythme de 5 véhicules tous les 6 pas (0,83). Deux traces de `./sim`, chiffre = vitesse :

Entrée saturée (`-L 12 -a 1 -p 0`) :

```
t=1 |0...........|
t=2 |01..........|   le premier avance, le suivant est posé en 0
t=3 |0..2........|   le nouveau a un écart nul : il attend
t=4 |01....3.....|   il avance enfin, le suivant est posé en 0
```

Bouchon de 4 véhicules (`-L 12 -c bouchon -N 4 -a 0 -p 0`) :

```
t=0 |0000........|
t=1 |000.1.......|   le premier part
t=2 |00.1..2.....|   le deuxième part au pas suivant
t=3 |0.1..2...3..|   le troisième aussi
```

**Le mécanisme.**
- Dans le bouchon, chaque véhicule est déjà en place une case derrière son meneur : il démarre au pas qui suit le départ de ce meneur.
- À l'entrée, le véhicule n'est posé en case 0 qu'après les déplacements, donc juste derrière un meneur qui vient de passer en case 1. Son écart est nul, il perd un pas.
- C'est la conséquence de la règle d'entrée (D21) combinée à la mise à jour synchrone (D13). Le code l'applique correctement.

L'identité « capacité de l'entrée = débit de sortie d'un bouchon », proposée le 11/12 dans la conversation de suivi, était donc fausse. La mesure de l'agent l'a montré.

**Décision de Vianney (12/12).** Le modèle reste le même. La capacité de l'entrée est une propriété de la règle d'entrée, documentée comme telle (R39). La question sera reprise à l'ajout du giratoire, en concevant ses entrées : c'est là que la file d'attente deviendra un point de conflit.

Piste à étudier à ce moment-là, sans rien décider : matérialiser la file d'attente par des cases en amont de la case 0, avec les véhicules en attente soumis aux mêmes règles. Elle se comporterait alors comme un bouchon. Poser le véhicule en attente dans une seule case virtuelle −1 ne suffirait pas : le défaut se reproduirait à la limite de cette case.

## 5. Décisions de Vianney (12/12)

- **Q1 (a)** : D29 et D30 validées, avec la convention du véhicule seul sur l'anneau (écart ≤ L − 1) et la mention « mode de mesure, D1 inchangée ». Textes en T1.
- **Q2 (a)** : modèle inchangé ; capacité de l'entrée reportée au giratoire (§4).
- **Q3 (a)** : D32 précise D19 (`assert`). Texte en T1.
- **Q4 (a)** : commits d'abord (T2), puis les corrections T3 et T4.
- Seuls l'outil de mesure (T3) et le faux échec (T4) sont corrigés maintenant ; les autres points vont dans `BUGS.md` (T5).

## 6. Points notés pour plus tard

Reportés dans `BUGS.md` (T5) : B1 à B8.

Vérifiés, sans correction :
- Les relances sur `EINTR` (R1), le gestionnaire installé avant le premier `fork` (R2) et `fflush(NULL)` avant `fork` sont corrects.
- `check_vehicles` distingue bien une sortie normale (code 0, emplacement inactif) d'une panne. Un véhicule tué après avoir posté `fini` est détecté au pas suivant.
- La relecture de `finish` par le fils est ordonnée par le sémaphore.
- `entry_cancel` (échec de `fork`) remet l'id, la file et les compteurs dans leur état d'avant l'entrée.
- Sur l'anneau, les passages comptés dans le parent par « position qui décroît » sont justes, puisque v ≤ L − 1.
- Le contrôle V2 sur l'anneau (rotation) ne lit pas de case non initialisée quand il n'y a aucun véhicule.
- `sem_timedwait` utilise `CLOCK_REALTIME` : si l'horloge système recule, la détection d'une panne est retardée, sans fausse panne. Acceptable.
