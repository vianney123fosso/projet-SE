# Consignes pour l'agent de code — tâche 5 (interface graphique)

Version 2 du 12/12. Rédigé pour Claude Code ; à valider par Vianney avant lancement (points P1 et P2 ci-dessous).
Spec de référence : `phase1_Route_et_Vehicules/Tache_05_interface.md`, version 2. En cas d'écart entre ce fichier et la spec, la spec prime : signaler l'écart.

## Points décidés par Vianney avant lancement

Le texte applique l'option recommandée. Si Vianney en choisit une autre, il corrige ce paragraphe avant de lancer l'agent.

- **P1 (spec §9) :** après la fin de la simulation, le parent attend la fermeture de l'affichage. Pendant cette attente, un Ctrl-C termine l'affichage par `SIGTERM`. *Option (a), recommandée.*
- **P2 :** commits. *Option (a), recommandée :* ordre explicite de Vianney, Claude Code commite localement à la fin de chaque étape, sans jamais pousser. Fichiers ajoutés un par un, format de `docs/methode.md`.
  - (b) Claude Code ne commite pas, continue, et donne à la fin la liste des fichiers par étape. Inconvénient : `makefile`, `cli.c` et les `main` changent à plusieurs étapes, ce qui rend les commits séparés difficiles après coup.
  - (c) Claude Code attend le commit de Vianney entre deux étapes. Contredit l'enchaînement demandé.

## Règles de travail

- **Enchaînement.** Les étapes 0 à 5 s'enchaînent d'une traite, avec le même niveau d'exigence à chaque étape. Claude Code ne s'arrête que si la spec est fausse ou incomplète : il présente alors les options et attend (`CLAUDE.md`, « Rôles »).
- **Fin de chaque étape qui touche au code :** les trois commandes de régression (étape 1), sorties montrées. Dire ce qui a été lancé et ce qui ne l'a pas été.
- **Documents :** `ETAT.md` et `BUGS.md` tenus à jour. La documentation change dans le même commit que le code qu'elle décrit.
- **Bilan :** un bilan par étape, dans le message de fin et dans `ETAT.md`. Il dit ce qui a été fait, les décisions appliquées, les commandes lancées et leurs résultats, les défauts ajoutés à `BUGS.md`, et les points de la spec qui ont posé question.
- **Bibliothèque graphique :** aucune n'est installée ni utilisée avant D41. Les étapes 6 et 7 commencent seulement après D41.

## Étape 0 — Point de départ

1. Lire la spec en entier.
2. Vérifier que T1 à T5 de `REVUE_CODE_2026-12-12.md` sont faites : D29 à D32 dans `journal.md`, estimateur corrigé, tests de processus corrigés, `BUGS.md` présent.
3. Si leurs commits ne sont pas faits : les faire selon P2 (a), avec les messages déjà proposés. Sous P2 (b) ou (c) : s'arrêter et le signaler.
4. Vérifier que `git status` est propre, à part `donnees/`.

## Étape 1 — Régression complète et Ctrl-C de `sim`

**1.1 `makefile`** (corrige l'échec de liaison des tests en ASan, relevé le 12/12) :
- variable `MODE` : `normal` (défaut), `verifs` (`-DVERIFS`), `debug` (`-g -O0 -fsanitize=address,undefined`, aussi dans `LDFLAGS`) ;
- objets **et** exécutables dans `build/$(MODE)/`. `CFLAGS` et `LDFLAGS` sont transmis à toutes les cibles, tests compris ;
- à la racine de la phase, `sim` et `sim_proc` restent disponibles comme liens vers `build/normal/` (usage habituel inchangé) ;
- `make debug` et `make verifs` restent des raccourcis vers `MODE=debug` et `MODE=verifs` ;
- cible `check` :
  1. construire le mode courant ;
  2. lancer `make test` dans ce mode ;
  3. lancer `./compare_phases.sh`, puis `tests/mort_vehicule.sh`, `tests/mort_parent.sh`, `tests/v14_interruption.sh`, `tests/interruption_sim.sh`, tous avec `BIN=build/$(MODE)` ;
  4. s'arrêter au premier échec en nommant le test.

  `echecs_fork.sh` reste manuel (R28).

**1.2 Scripts.** Tous les scripts de test lisent les exécutables dans `$BIN` (défaut `.`). `compare_phases.sh` reçoit en plus les deux cas de V13 dans sa suite par défaut :
- `-L 500 -a 1 -p 0.2 -T 5000` ;
- `-L 500 -c pleine -a 1 -p 0.2 -T 5000`.

**1.3 Ctrl-C de `sim`** (D37) :
- `main.c` reçoit le même gestionnaire de `SIGINT` que `main_proc.c` : `sigaction`, sans `SA_RESTART`, indicateur testé entre deux pas ;
- même message sur la sortie d'erreur, fichiers fermés proprement, code 0.

Nouveau test `tests/interruption_sim.sh` :
1. `sim -T 10000000` lancé dans son propre groupe ;
2. `SIGINT` après 0,5 s ;
3. vérifier : code 0 ; message d'interruption ; chaque ligne de `trace.csv` et de `compteurs.csv` a le bon nombre de champs ; dernier t identique dans les deux fichiers.

**1.4 Commandes de régression,** à utiliser à la fin de chaque étape :

```
make clean && make check
make clean && make check MODE=verifs
make clean && make check MODE=debug
```

**1.5 `.claude/rules/code.md`,** section « Construction et vérification » : remplacer la routine actuelle par ces trois commandes.

**1.6 `BUGS.md` :**
- B2 → corrigé ;
- ajouter, avec le statut « corrigé » : « `make debug` : les tests ne se lient pas, les options ASan/UBSan ne leur sont pas transmises » et « `sim` ne gère pas `SIGINT` : trace coupée en pleine ligne ».

**Fin.** Les trois commandes passent ; commit selon P2.

## Étape 2 — Documentation de la tâche 5 (aucun code)

Reporter les textes tels quels. Si un texte ne s'insère pas proprement (numéro déjà pris, section absente), s'arrêter et proposer l'ajustement.

**2.1 Fichiers à placer :**
- déplacer `Tache_05_interface.md` dans `phase1_Route_et_Vehicules/` (`git mv` s'il est suivi) : un seul exemplaire ;
- ajouter `docs/analyse_interface.md` et `docs/brief_interface.md`, fournis avec ces consignes. Documents de travail, cités par D33 à D40.

**2.2 `journal.md`.** Ajouter D33 à D40 au tableau des décisions.
- Texte : copié mot pour mot depuis la spec, §2, colonne « Décision ».
- Date : 12/12.
- Statut : « en vigueur » pour D39 et D40 ; pour D33 à D38, le statut que Vianney donne en validant la version 2 (« en vigueur » s'il l'a validée avant le lancement).
- Justification : « choix de Vianney (12/12) : C2 avec emprunts à C1 (`Tache_05_interface.md` §1, `docs/analyse_interface.md`) ; version 2 après revue de l'agent ».

Ajouter la ligne de séance du 12/12 : « décisions D33 à D40 ; tâche 5 ouverte ; G0 confiée à Vianney ; étapes 1 à 5 confiées à l'agent ; `make check` en trois modes ; Ctrl-C de `sim` ».

**2.3 `SPEC.md`.** §9, ajouter :
> - Tâche 5 : `-r fichier` enregistre une observation par pas, terminée par un marqueur de fin (format : `docs/format_observation.md`) ; `-g programme` lance un consommateur de la ressource observable (D33 à D38). Sans ces options, la sortie est inchangée.
> - Ctrl-C : `sim` et `sim_proc` terminent le pas en cours, ferment les fichiers et rendent le code 0 (D37).

§10, ajouter la ligne :
> | 5 | Interface graphique (`Tache_05_interface.md`, sous-tâches G0 à G4) | G0 : Vianney ; G1, G2 : en cours ; G3, G4 : après D41 |

**2.4 `CLAUDE.md` :**
- **Premier paragraphe,** après « …et, plus tard, à montrer la solution SE. », ajouter :
  > L'interface graphique fait partie du projet (tâche 5).
- **« Où se trouve quoi »,** remplacer `` - `rapport/` : rapport LaTeX. `outils/` : scripts de figures. `donnees/` : sorties. `` par :
  > - `phase1_Route_et_Vehicules/visu/` : programme d'affichage (tâche 5), seul code qui dépend d'une bibliothèque graphique. `phase1_Route_et_Vehicules/tools/` : outils C (`obs_dump`).
  > - `rapport/` : rapport LaTeX. `outils/` : scripts Python d'analyse des données pour le rapport. `donnees/` : sorties.
- **« Périmètre »,** ajouter à la fin :
  > Langages (D39) : tout le projet est en C ; C++ seulement si une décision le prévoit. Python uniquement pour l'analyse des données du rapport (`outils/`), jamais pour le simulateur ni pour l'interface.

**2.5 `.claude/rules/code.md`.** « Style », après « Pas de bibliothèque externe sans accord. », ajouter :
> - Aucun en-tête de bibliothèque graphique hors de `visu/`. `sim`, `sim_proc`, `obs_dump`, `make`, `make test` et `make check` ne dépendent d'aucune bibliothèque graphique (D33).
> - Le processus « simulation » reste à un seul thread et ne charge aucune bibliothèque graphique : il fait `fork` à chaque entrée, et après un `fork` dans un programme à plusieurs threads le fils ne peut appeler que des fonctions sûres vis-à-vis des signaux jusqu'à `execve` (`man 2 fork`, DESCRIPTION). L'affichage est lancé par `fork` + `exec` (D33).
> - Toute donnée affichée passe par l'observation (`observ.h`) ; `visu` ne lit jamais l'état interne de la simulation (D34, D35). Toute structure écrite dans un fichier ou dans le segment est mise à zéro avant d'être remplie. Tout changement de format augmente sa version et met à jour `docs/format_observation.md`.

« Modèle », remplacer « Le code C ne trace pas de figures ; `outils/` s'en charge. » par :
> Les figures du rapport sont tracées par `outils/` (Python, analyse seulement, D39). L'affichage en direct et la relecture sont en C, dans `visu/` (tâche 5).

**2.6 `docs/correspondance-se.md`.** Remplacer la ligne « Affichage » du tableau par :

| Élément du trafic | Élément SE | Problème classique | Mécanisme POSIX envisagé | Décision |
|---|---|---|---|---|
| Affichage | processus `visu`, lancé par le parent ; le parent reste à un seul thread | sûreté après `fork` dans un programme à plusieurs threads (`man 2 fork`, DESCRIPTION) | `fork` puis `execv` ; échec de `exec` remonté par un tube `O_CLOEXEC` ; `waitpid` | D33, D38 |
| Ressource observable | tampon circulaire de K_obs observations, dans un segment distinct de celui de la simulation ; producteur : le parent ; consommateur : `visu` | producteur/consommateur borné | `memfd_create`, `mmap`, `madvise(MADV_DONTFORK)` ; sémaphores `empty`, `full` (`pshared = 1`) ; compteur atomique `written` | D34 à D36 |
| Fin du flux | marqueur de fin hors du tampon : cause posée, puis un `full` de plus | terminaison d'un producteur/consommateur | `_Atomic` `end_cause` ; `read == written` au réveil signale le marqueur | D35, D36 |
| Commandes de l'affichage | pause, pas à pas et vitesse par le rythme de consommation ; arrêt par signal | contre-pression ; signaux | tampon plein : le parent attend `empty` par tranches de 100 ms ; arrêt : `kill(parent_pid, SIGINT)` après contrôle de `getppid()` ; le consommateur ignore `SIGINT` (`man 7 signal`, « Signal dispositions ») | D37 |
| Fermeture de l'affichage, mort du parent | fin du consommateur ; disparition du producteur | détection sans délai arbitraire | `waitpid(WNOHANG)` côté parent ; `getppid() != parent_pid` côté consommateur | D38 |
| Plusieurs consommateurs (plus tard) | affichage, enregistrement, statistiques | lecteurs/rédacteurs | — | non décidé |

**2.7 `docs/notations.md`.** Ajouter :

| Symbole | Nom dans le code | Signification | Nature | Unité modèle | Unité physique | Décision |
|---|---|---|---|---|---|---|
| `K_obs` | `OBS_SLOTS` | emplacements du tampon de la ressource observable (provisoire : 64) | paramètre | observation | — | D34 |
| `M_obs` | — | observations gardées par `visu` pour revenir en arrière en direct (provisoire : 1 000) | paramètre | observation | — | tâche 5 |
| — | `Observation` | état visible à `t` : compteurs, véhicules (id, cellule, vitesse), processus vivants | observable | — | — | D35 |
| — | `ObsTopology` | cellules, coordonnées de dessin, types, successeurs | paramètre | — | — | D35 |
| — | `written` | observations publiées dans le tampon | observable | observation | — | D34 |
| — | `end_cause` | cause de fin : normale, interruption, panne | observable | — | — | D35 |

**2.8 `BUGS.md`.** B1 (environnement Python) : P1 → P2. Raison : D39 ; B1 ne concerne plus que les figures du rapport.

**2.9 `RISQUES.md`.** Ajouter, aux numéros libres suivants :
- **Bibliothèque graphique absente ou de version différente sur une autre machine** (celle du prof). Impact : `visu` ne se construit pas. Traitement : instructions dans `README.md` ; sources intégrées au dépôt si besoin (à décider avec D41). Statut : ouvert.
- **`visu` vivant mais figé.** Impact : le tampon se remplit et la simulation attend. Traitement : Ctrl-C arrête la simulation, puis un second Ctrl-C termine l'affichage (P1). Statut : traité par conception, à vérifier en G4.
- **Dépendance à Linux :** `memfd_create`, `madvise(MADV_DONTFORK)`, `prctl`. Traitement : à mentionner dans le rapport ; la portabilité est hors du périmètre. Statut : accepté.
- **Réorganisation du dépôt avant le giratoire (D40).** Impact : chemins, `makefile`, règles. Traitement : décision à prendre avant la première tâche du giratoire. Statut : ouvert.

**2.10 `.gitignore`.** Ajouter :
- `essais/` ;
- `*.obs` ;
- `phase1_Route_et_Vehicules/obs_dump` ;
- `phase1_Route_et_Vehicules/visu/visu`.

(`build/` est déjà ignoré.)

**2.11 `ETAT.md`.** Prochaine action : étape 3 (G1).

**Fin.** Aucun fichier de code modifié ; commit selon P2.

## Étape 3 — G1 : observation et enregistrement (sans fenêtre)

Spec : §3, §5 (`-r`), §6.

**À faire :**
- `include/observ.h`, `src/observ.c` :
  - structures et `static_assert` du §3 ;
  - construction d'une observation à partir de `State` : `memset` à 0, véhicules triés par id croissant, `processes` = processus véhicules vivants (0 pour `sim`) ;
  - écriture et lecture d'un fichier `.obs`, marqueur de fin compris ;
  - lecteur avec les codes 0, 1, 2 du §3.
- `src/topo.c` : topologie de la route et de l'anneau (§3).
- `cli.c` : option `-r fichier`.
- `main.c`, `main_proc.c` : observation à t = 0, puis après chaque pas (mise en régime `-w` comprise). Marqueur de fin dans tous les cas où le programme se termine lui-même :
  - cause `NORMAL` ;
  - cause `INTERRUPTED` (Ctrl-C) ;
  - cause `FAULT` (panne d'un véhicule, ou échec de `proc_start`), sans publier le pas en cours.
- `tools/obs_dump.c` : lecture de fichier ; `--modele` n'affiche que les champs du modèle (sans `processes`) ; codes de retour du §3.
- `docs/format_observation.md` : format version 1 (topologie, observation, marqueur, codes de `obs_dump`).
- `makefile` : `obs_dump` dans `all` ; tests ajoutés à `make test` ou à `check`.

**Tests (dans `check`) :**
- **non-interférence :** CSV identiques avec et sans `-r`, pour `sim` et `sim_proc`, sur la suite de `compare_phases.sh` ;
- **D28 étendue :** `obs_dump --modele` identique entre `sim` et `sim_proc` sur la même suite ;
- **aller-retour** (test C) : une topologie, deux observations et un marqueur écrits puis relus sont identiques octet par octet (`memcmp`) ;
- **V5 :** `obs_dump` du scénario V5 donne les positions et vitesses attendues aux pas 0, 1 et 2 ;
- **format invalide** (fichiers fabriqués par un test C) : nombre magique faux, version fausse, t non consécutif, données après le marqueur → code 1 et message ;
- **fichier tronqué :** un fichier complet coupé au milieu d'une observation, puis juste avant le marqueur → code 2 et « enregistrement interrompu » ;
- **Ctrl-C avec `-r`,** pour `sim` et `sim_proc` : le fichier se termine par le marqueur `INTERRUPTED` (`obs_dump` : code 0).

**Fin.** Les trois commandes de régression passent ; `ETAT.md` et `BUGS.md` à jour ; commit selon P2.

## Étape 4 — G2 : ressource observable (sans fenêtre)

Spec : §4, §5 (`-g`), §6.

**À faire :**
- `include/obsbus.h`, `src/obsbus.c`, côté producteur et côté consommateur, exactement comme le §4 :
  - lancement avec tube `O_CLOEXEC` ;
  - `MADV_DONTFORK` ;
  - descripteur fermé par le parent ;
  - publication avec tranches de 100 ms ;
  - abandon sur interruption, détachement (D38) ;
  - marqueur hors du tampon ;
  - attente du consommateur avec `SIGTERM` au Ctrl-C suivant (P1) ;
  - invariants du consommateur en `-DVERIFS`.
- `cli.c` : option `-g programme`.
- `main.c`, `main_proc.c` : lancement avant les véhicules ; ordre de fin du §4.
- `proc.h`, `proc.c` : découpage du §6. `proc_destroy` et `proc_abort` gardent leur comportement pour les tests existants.
- `tools/obs_dump.c`, mode direct (`--fd N --dossier D`) : écrit `D/direct.obs` (topologie lue dans le segment, observations, marqueur). Options de test :
  - `--lent` : 50 ms après chaque observation lue ;
  - `--pause-apres N` : cesse de consommer après N observations, mais continue de surveiller le parent ;
  - `--quitter-apres N` : se termine après N observations, code 0.
- `tests/consommateurs/` : petits scripts qui lancent `obs_dump` avec une option de test, puis les arguments reçus. Par exemple `pause10.sh` : `exec "$BIN/obs_dump" --pause-apres 10 "$@"`. `-g` ne transmet que `--fd` et `--dossier`.
- Build de test `k1` : `-DOBS_SLOTS=1`, objets et exécutables dans `build/k1-$(MODE)/`, utilisé par le test de livraison complète.
- `docs/format_observation.md` : disposition du segment et protocole (§4).

**Tests (dans `check`).** Tous comptent à la fin les processus non zombies du groupe de la simulation (`ps -o stat= -g "$pid" | grep -vc '^Z'`), qui doivent être 0. Pour tuer un véhicule, choisir un fils de `sim_proc` dont le nom est `sim_proc`, pas le consommateur.

1. **Livraison complète :** `-g ./obs_dump -r ref.obs` → `direct.obs` identique octet par octet à `ref.obs`. Pour `sim` et `sim_proc`, avec K_obs = 64 et avec le build `k1`.
2. **Consommateur lent** (`--lent`, T = 100) : livraison complète, code 0, aucune panne signalée.
3. **Arrêt, tampon plein, consommateur en pause** (`--pause-apres 10`, T grand) :
   - premier `SIGINT` au parent après 1 s : le parent reste vivant, en attente de l'affichage ;
   - second `SIGINT` : l'affichage est terminé, le parent finit avec le code 0 ;
   - vérifier : CSV complets ; `ref.obs` terminé par le marqueur `INTERRUPTED`.
4. **Consommateur tué** en cours de route (`kill -KILL`) : code 0 ; CSV identiques à une exécution sans `-g` (mêmes paramètres, même graine) ; message « affichage terminé » sur la sortie d'erreur.
5. **Consommateur qui quitte, tampon jamais plein** (`--quitter-apres 20`, K_obs = 64, T = 200) : code 0 ; CSV identiques à une exécution sans `-g` ; message « affichage terminé ».
6. **Ctrl-C envoyé à tout le groupe** (`kill -INT -- -$pgid`) pendant une exécution, consommateur normal : code 0 ; `direct.obs` et `ref.obs` lisibles par `obs_dump` (code 0), terminés par le marqueur `INTERRUPTED`.
7. **Panne d'un véhicule avec `-g`** (`kill -KILL` d'un véhicule) : code 1, message de panne ; `direct.obs` et `ref.obs` terminés par le marqueur `FAULT`.
8. **Programme introuvable** (`-g ./nexiste_pas`) : code 1, message `impossible de lancer`, aucun véhicule créé.
9. **Parent tué** (`kill -KILL` du parent) : les véhicules meurent ; le consommateur se termine en moins d'une seconde ; `obs_dump direct.obs` rend le code 2.
10. **`sim` avec `-g`, puis Ctrl-C :** code 0, CSV complets, `direct.obs` terminé par `INTERRUPTED`.

**Fin.** Les trois commandes de régression passent ; `ETAT.md` et `BUGS.md` à jour ; commit selon P2.

## Étape 5 — Bilan

Bilan des étapes 1 à 4, comme indiqué dans les règles de travail. Prochaine action dans `ETAT.md` : G0 (Vianney), puis D41.

## G0 — Pour Vianney : essai de la bibliothèque (hors du dépôt)

Dans `essais/` (ignoré par git) :
1. `apt-cache policy libraylib-dev` : installer le paquet s'il existe, sinon compiler raylib depuis ses sources.
2. Ouvrir une fenêtre (exemple « basic window » de raylib).
3. Compter les threads du processus après l'ouverture de la fenêtre : `ls /proc/<pid>/task | wc -l`.
4. Dessiner 30 cases en ligne et un carré qui avance d'une case par pas, avec une touche pour pause et pas à pas.
5. Afficher « écart » avec son accent : police TTF (par exemple DejaVu Sans) chargée par `LoadFontEx` avec ses points de code.
6. Dessiner 1 000 rectangles et afficher le temps par image.
7. Facultatif : même essai avec Dear ImGui.

**Résultat :** choix de la bibliothèque, version, commandes d'installation, nombre de threads, temps par image. Il devient **D41** : bibliothèque, accord pour cette dépendance limitée à `visu/`, installation (paquet ou sources dans le dépôt).

## Étape 6 — G3 : `visu` en relecture (après D41)

Spec : §3, §6, §7. Ce qui dépend de la bibliothèque (appels de fenêtre, de dessin, de texte, de boutons) suit D41 ; le reste est fixé ici.

**Organisation de `visu/`.** Les modules sans dépendance graphique sont testés par `make test`, sans la bibliothèque :
- `source.c` : source d'observations, version « fichier » (lecture complète en mémoire, avec contrôle des codes du §3) ;
- `timeline.c` : chronologie (observation courante, avance, recul, début, fin) ;
- `layout.c` : passage des coordonnées de cellule aux pixels (boîte englobante de la topologie, marge, mise à l'échelle) ; couleur d'un véhicule selon sa vitesse, une couleur par valeur de 0 à v_max, palette séquentielle lisible ;
- `main.c`, `draw.c` : fenêtre, dessin, commandes. Seuls fichiers qui incluent la bibliothèque.

**Fonctions :**
- **Dessin :**
  - cellules selon la topologie (ligne ou cercle) ;
  - véhicules colorés selon leur vitesse, avec la légende ;
  - t, compteurs, nom du fichier ;
  - temps par image.
- **Commandes, provisoires :** espace = lecture/pause ; → et ← = pas avant et arrière ; + et − = vitesse de lecture (1, 2, 5, 10, 20, 60 pas/s) ; Début et Fin.
- **Capture :** une touche (F12) enregistre l'image dans `donnees/captures/`.
- **Fin d'enregistrement :**
  - fichier tronqué (code 2) : contenu affiché, avec « enregistrement interrompu » ;
  - fichier invalide (code 1) : message, puis fin avec le code 1.
- **Fermeture de la fenêtre :** code 0.
- **Textes** en français avec accents : police TTF fournie selon D41.

**Build :** `make visu` (avec `MODE`), hors de `all`, `test` et `check` ; dépendance déclarée selon D41 (`pkg-config` ou sources du dépôt).

**Tests (dans `check`, sans fenêtre) :**
- `source.c` sur les fichiers de G1 : V5, tronqué, invalide ;
- `timeline.c` : avance, recul et bornes ;
- `layout.c` : positions de 3 cellules connues, sur la route puis sur l'anneau ; couleur de v = 0 et de v = v_max.

**Contrôle visuel** (Vianney) : relire V5 et une simulation de 500 pas ; captures jointes au bilan.

**Fin.** Régression verte ; `make visu` passe dans les trois modes ; `README.md` complété (installation, `visu fichier.obs`, touches) ; commit selon P2.

## Étape 7 — G4 : `visu` en direct (après G3)

Spec : §4 (côté consommateur), §5.

**À faire :**
- **Source « tampon »** dans `source.c`, mêmes fonctions que la source « fichier » :
  - rattachement (`--fd N --dossier D`) ;
  - attente non bloquante de `full` à chaque image ;
  - détection du marqueur et du parent disparu (§4).
- **Rythme :**
  - en lecture, une observation consommée par période (vitesse choisie) ;
  - en pause, rien n'est consommé (le tampon se remplit, la simulation attend) ;
  - pas avant : avance dans l'historique, ou consomme une observation si on est sur la plus récente ;
  - pas arrière : dans les M_obs dernières observations gardées.
- **Bouton arrêt :** `kill(parent_pid, SIGINT)` seulement si `getppid() == parent_pid`.
- **Panneau SE :**
  - t affiché ;
  - processus vivants ;
  - avance de la simulation (`written − read`) et K_obs ;
  - état : en cours, en pause, terminée, interrompue, panne, parent disparu.
- **Fin de simulation, quelle qu'en soit la cause :** l'état final reste affiché jusqu'à la fermeture de la fenêtre (P1).

**Tests :**
- la source « tampon » est testée sans fenêtre par un petit programme de test qui la lit comme `obs_dump` : livraison complète, marqueur, parent disparu ;
- les tests de G2 restent verts.

**Contrôle visuel et scénarios** (Vianney ; l'agent fournit un script qui compte les processus restants) :
1. fin normale, puis fermeture de la fenêtre ;
2. fermeture de la fenêtre en cours de route : la simulation finit seule (code 0) ;
3. bouton arrêt ;
4. pause, puis Ctrl-C deux fois dans le terminal ;
5. `kill -KILL` du parent : « parent disparu ».

Après chaque scénario, aucun processus ne reste. Captures jointes au bilan.

**Fin.** Régression verte ; scénarios faits ; M_obs confirmé ou corrigé ; `README.md` complété (`-g ./visu/visu`) ; commit selon P2.