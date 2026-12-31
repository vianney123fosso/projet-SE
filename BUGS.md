# Défauts à corriger

Tenu par Claude, créé le 12/12 (`docs/archives/REVUE_CODE_2026-12-12.md`, T5). Contient les défauts du code,
des tests, des outils et de la documentation en retard sur le code. Les risques et les
questions ouvertes restent dans `RISQUES.md` ; un défaut qui en vient y renvoie (Rxx).

Priorité : **P1** bloque la tâche suivante ou fausse un résultat ; **P2** gêne la validation
ou la reprise du travail ; **P3** forme, nettoyage. Classement par priorité, puis ancienneté.

Statut : `ouvert`, `corrigé` (avec le commit), `abandonné` (avec la raison).

À chaque fin de tâche : ajouter les défauts trouvés, mettre à jour les statuts, signaler
dans `ETAT.md` les P1 ouverts.

| ID | Priorité | Défaut | Fichiers | Correction prévue | Statut |
|---|---|---|---|---|---|
| B1 | P2 | `matplotlib` ne se charge pas (conflit avec NumPy 2) : aucune figure du rapport. P1 → P2 le 12/12 : D39, B1 ne concerne plus que les figures du rapport | `outils/requirements.txt` | environnement virtuel `.venv` (déjà ignoré par git) : `python3 -m venv .venv && .venv/bin/pip install -r outils/requirements.txt` ; vérifier `import matplotlib, numpy` ; figer les versions obtenues dans `requirements.txt` | ouvert |
| B2 | P2 | Pas de commande unique de régression : `make test` ne lance ni `compare_phases.sh` ni les tests shell ; V13 (deux cas) absent de la suite par défaut de `compare_phases.sh` | `makefile`, `compare_phases.sh` | ajouter les deux cas de V13 à la suite par défaut ; cible `make check` qui lance `make test`, `compare_phases.sh`, `mort_vehicule.sh`, `mort_parent.sh`, `v14_interruption.sh`, s'arrête au premier échec et le nomme ; `echecs_fork.sh` reste manuel (R28) | corrigé (`26a46d6`) |
| B3 | P2 | `SPEC.md` ne décrit ni l'anneau (D29), ni les configurations de départ (D30), ni la panne d'un véhicule (D31), que le code applique | `SPEC.md` | proposer le texte à Vianney | ouvert |
| B4 | P3 | Ligne « Séances » de la phase 3 du journal : « R3 en option (a) », alors que D31 s'applique | `journal.md` | proposer la correction à Vianney | ouvert |
| B5 | P3 | Format de sortie réel (en-tête complété, colonne `passages`) absent du §7 de la spec de la tâche 2 (R38) | `Tache_02_plusieurs_vehicules.md` | reporter le format | corrigé (polissage, commit à venir) |
| B6 | P3 | `docs/notations.md` cite encore le champ `length` (R24) | `docs/notations.md` | remplacer par « — (l = 1, D12) » | corrigé (polissage, commit à venir) |
| B7 | P3 | `test_proc.c` teste deux fois la route pleine à L = 500 (placement manuel et `START_FULL`) | `tests/test_proc.c` | garder seulement `START_FULL`, qui passe par le même chemin que `sim_proc` | corrigé (polissage, commit à venir) |
| B8 | P3 | `echecs_fork.sh` dépend de la charge de la machine (R28) | `tests/echecs_fork.sh` | reste manuel ; à revoir si le test devient nécessaire | ouvert |
| B9 | P3 | `proc.h` : la déclaration de `proc_start` s'est glissée entre le commentaire de `proc_place` et sa déclaration ; `proc_start` n'a pas de commentaire | `include/proc.h` | remettre le commentaire au bon endroit et décrire `proc_start` | corrigé (polissage, commit à venir) |
| B10 | P3 | D29 dit « `-N` obligatoire » avec `-A`. Le code ne l'exige que pour les départs `aleatoire` (défaut en anneau) et `bouchon` ; avec `-c vide` ou `-c pleine`, `-N` est refusé, car le nombre de véhicules est déjà fixé | `src/cli.c`, `journal.md` | garder le code et préciser D29, ou aligner le code ; au choix de Vianney | ouvert |
| B11 | P3 | Le texte de V14 cite encore `pgrep` sur le nom de l'exécutable ; le test compte les processus non zombies du groupe de la simulation | `Tache_03_processus.md` | reporter la méthode du test | corrigé (polissage, commit à venir) |
| B12 | P2 | `make debug` : les tests ne se lient pas, les options ASan/UBSan ne leur sont pas transmises | `makefile` | variable `MODE`, objets et exécutables dans `build/$(MODE)/`, options transmises à toutes les cibles | corrigé (`26a46d6`) |
| B13 | P2 | `sim` ne gère pas `SIGINT` : trace coupée en pleine ligne | `src/main.c` | même gestionnaire que `sim_proc` (`src/interrupt.c`, D37) ; test `tests/interruption_sim.sh` | corrigé (`26a46d6`) |
| B14 | P3 | La commande `/fin-session` décrit encore l'ancienne routine (`make debug` puis `./sim`) ; `./sim` est maintenant toujours l'exécutable du mode normal | `.claude/skills/fin-session/SKILL.md` | remplacer par les trois commandes de `.claude/rules/code.md` | corrigé (polissage, commit à venir) |
| B15 | P3 | `v14_interruption.sh` attend la fin de `sim_proc` sans limite : si Ctrl-C était ignoré, le test ne finirait pas et remplirait `/tmp` (arrivé le 12/12 avec la première version d'`interruption_sim.sh`, corrigée depuis) | `tests/v14_interruption.sh` | attente bornée, comme dans `interruption_sim.sh` | corrigé (polissage, commit à venir) |
| B16 | P2 | Le consommateur lancé par `-g` hérite de `trace.csv`, `compteurs.csv` et du fichier `-r`, ouverts en écriture (vu dans `/proc/<pid>/fd`) | `src/output.c`, `src/observ.c` | `FD_CLOEXEC` dès l'ouverture ; test : le consommateur n'a que 0, 1, 2 et son `direct.obs` | corrigé (`d9062e8`) |
| B17 | P2 | Les objets de raylib ne dépendent pas du `makefile` : un changement d'option (`SUPPORT_SCREEN_CAPTURE=0`) ne les recompile pas. Trois captures `screenshot00N.png` sont dans le dépôt (`3a7526e`) | `makefile`, `.gitignore` | dépendance à `$(MAKEFILE_LIST)` ; retirer les trois PNG ; ignorer `screenshot[0-9]*.png` | corrigé (`f822c07`) |
| B18 | P3 | `bus_close` : entre la récupération de l'affichage par `waitpid` et la remise à 0 de `interrupt_term_pid`, un Ctrl-C peut envoyer `SIGTERM` à un pid réattribué | `src/obsbus.c` | attendre par `waitid(..., WEXITED \| WNOWAIT)`, remettre `interrupt_term_pid` à 0, puis récupérer le fils | corrigé (`e45805d`) |
| B19 | P3 | Relecture : captures dans `../donnees/captures`, quel que soit l'emplacement du fichier `.obs` et le dossier courant | `visu/main.c` | captures dans `<dossier du .obs>/captures`, comme en direct | corrigé (`efa5d24`) |
| B20 | P3 | Le message « capture enregistrée » reste affiché 4 s même si t a changé | `visu/main.c` | l'effacer quand t change | corrigé (`f12bdb4`) |
| B21 | P3 | Fichiers de travail à la racine du dépôt | racine, `docs/archives/` | y déplacer `PROMPT_*`, `SUIVI_*`, `CONSIGNES_*`, `DECISIONS_A_PRENDRE.md`, `reponses.md`, `REVUE_CODE_*` ; mettre à jour les renvois | corrigé (`c6fe795`) |
| B22 | P3 | Signalé en tâche 9 : « sorties = 256 » figé au giratoire témoin (`-a 0.7 -q 20 -s 1`). Sans affichage, pas reproduit (245 sorties à t = 256, 500 à t = 500). Cause du blocage observé : la voie intérieure se remplit (40/40) sans aucun véhicule dans son dernier tronçon, cycle pur (R69), sans la garde G2 non implémentée ; les files gauches saturent | `src/modele/giratoire.c` | comportement du modèle, pas un défaut du code | abandonné (modèle) |

B1 à B8 viennent de la revue du 12/12 ; B9 à B11 ont été relevés pendant T1 à T4 ;
B12 à B15 pendant la préparation et les étapes 1 à 4 de la tâche 5 ; B16 à B21 viennent de la
revue du 13/12 (sur `3a7526e`).
| B23 | P3 | Audit tâche 10 : à α = 1, p = 0, priorité à l'anneau, débit ≈ 1,3 sortie/pas et anneau peu occupé. La fenêtre de R24 (6 cellules de la voie extérieure, sortants compris) limite les entrées | `src/modele/giratoire.c` (`window_free`) | règle appliquée à la lettre ; affiner R24 serait une décision | pas un défaut (modèle) |

