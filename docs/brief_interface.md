# Interface graphique — brief (version 2)

> Document de travail du 12/12, conservé pour la traçabilité. Les décisions retenues sont D33 à D40 (`journal.md`) et la spec `phase1_Route_et_Vehicules/Tache_05_interface.md` ; elles priment en cas d'écart. Correction du 12/12 : le passage de `man 2 fork` cité est dans la section DESCRIPTION, pas NOTES ; il ne parle pas de bibliothèques graphiques. Le fait qu'une bibliothèque graphique crée des threads est à mesurer en G0.

Version 2 du 12/12. Elle remplace la version 1, qui proposait un visualiseur en Python, contraire à la consigne.

Cadre fixé par Vianney :
- l'interface graphique fait partie du projet, au même titre que la simulation ;
- tout le projet est en C ou C++ ;
- Python ne sert qu'à collecter et analyser les données du rapport (`outils/`).

Document de discussion : les décisions à prendre sont au §10.

## 1. Ce que l'interface doit montrer

| Besoin | Quand |
|---|---|
| Le modèle qui fonctionne : route, puis giratoire, véhicules, piétons, à chaque pas | dès maintenant, puis à chaque tâche |
| Les compteurs et l'état de la simulation : entrées, sorties, file, pas courant | dès maintenant |
| Le problème de SE : processus vivants, ressources occupées, attentes, famine | à partir des zones de conflit du giratoire |
| Le pilotage : pause, pas à pas, vitesse, arrêt | dès la première version en direct |

Le troisième besoin n'existe pas encore dans le code : aujourd'hui aucun processus n'attend une ressource. L'architecture doit quand même pouvoir le porter plus tard sans être refaite.

## 2. La contrainte qui structure tout

La fenêtre ne doit pas vivre dans un processus qui fait `fork`.

Une bibliothèque graphique peut créer des threads (à mesurer en G0) et ouvre une connexion au serveur d'affichage. Or `man 2 fork` (section DESCRIPTION) dit qu'après un `fork` dans un programme à plusieurs threads, le fils ne peut appeler que des fonctions sûres vis-à-vis des signaux (`man 7 signal-safety`), tant qu'il n'a pas appelé `exec`. Nos véhicules appellent `sem_wait`, et le build ASan alloue de la mémoire. Une fenêtre dans le processus « simulation » exposerait donc à des blocages rares et difficiles à reproduire.

Conséquence : l'affichage est **un processus du projet à part entière**, créé par le parent et distinct des véhicules. Le parent garde son rôle (D26 : il est seul à écrire l'état observable) et ne charge jamais de bibliothèque graphique.

C'est aussi un point fort pour le chapitre SE : l'architecture de l'interface découle d'une contrainte du système, pas d'une préférence.

## 3. Principes d'une intégration saine

Ces principes valent quelle que soit la bibliothèque choisie.

1. **Couches à sens unique.**

   ```
   modèle (sim.c) → protocole SE (proc.c) → observation (observ.c) → transport → affichage (visu/)
   ```

   Une couche ne connaît que celle d'avant. Le modèle n'inclut jamais un en-tête graphique. `sim` et `sim_proc` se compilent et se testent sans bibliothèque graphique ni écran.
2. **Une couche « observation ».** À la fin de chaque pas, le parent construit une observation : ce qui est visible à t (véhicules, compteurs, processus, plus tard ressources et attentes). C'est une structure dédiée, distincte de `State`. L'affichage ne connaît qu'elle. On peut ainsi changer l'état interne sans toucher à l'interface, et inversement.
3. **Une seule source pour la géométrie.** La topologie (cellules, successeurs, coordonnées de dessin, types : route, anneau, zone de conflit, passage piéton) est produite par le code C du modèle, et envoyée une fois au début. L'affichage la dessine sans la recalculer. Pour le giratoire, elle viendra de la géométrie du rapport (chapitre 5) : une seule définition, mathématique.
4. **Un contrat écrit et versionné.** Le format de l'observation et de la topologie est défini dans un en-tête commun (`observ.h`) et décrit dans `docs/format_observation.md`. Il porte un numéro de version, augmenté à chaque changement.
5. **Non-interférence vérifiée.** Avec ou sans interface, la simulation produit exactement les mêmes CSV. C'est un test, intégré à `make check`. L'interface n'agit sur la simulation que par des commandes explicites (pause, pas à pas, vitesse, arrêt), lues par le parent entre deux pas.
6. **Mode sans fenêtre par défaut.** Les tests, les mesures et les comparaisons tournent sans interface. L'interface s'active par une option (`-g`).
7. **Chaque tâche inclut son affichage.** Toute spec de tâche future (deux voies, giratoire, piétons, zones de conflit) a une section « Observation et affichage » : quelles données nouvelles, comment elles sont dessinées. Le résultat visuel fait partie du critère de fin de la tâche (consigne : résultat visuel à chaque étape). Seules les améliorations de confort ou d'esthétique sont des hors-séries.

## 4. Architecture des processus

```
                 ┌──────────────── simulation (parent) ────────────────┐
                 │  modèle, barrière, compteurs, observation à chaque pas │
                 └───┬───────────────┬───────────────────┬──────────────┘
           fork      │      fork     │        fork + exec│  tube observations →
                     ▼               ▼                   ▼  ← tube commandes
               véhicule 1  …   véhicule n            affichage (visu)
```

Deux façons de faire passer l'observation du parent à l'affichage.

### (A) Exécutable séparé, lancé par `fork` + `exec`, relié par deux tubes

- L'affichage est un programme C à part (`visu`). Le parent le lance par `fork` puis `exec`, au démarrage, avant les véhicules. Après `exec`, c'est un processus neuf : la contrainte du §2 ne se pose plus.
- **Tube 1, parent → affichage :** la topologie au début, puis une observation par pas.
- **Tube 2, affichage → parent :** les commandes (pause, pas à pas, vitesse, arrêt), lues par le parent entre deux pas avec `poll`, sans bloquer.
- Le même programme relit un enregistrement : `sim -r fichier.obs` enregistre, `visu fichier.obs` rejoue, avec retour en arrière possible.
- **Rythme :** si l'affichage lit plus lentement, le tube se remplit (64 Kio par défaut sous Linux, `man 7 pipe`) et le parent attend. L'affichage impose son rythme sans protocole supplémentaire.
- **Contenu SE :** `fork` + `exec`, tubes, producteur-consommateur à tampon borné géré par le noyau, `SIGPIPE`.

### (B) Processus forké sans `exec`, lecture d'un instantané en mémoire partagée

- Le parent crée le processus d'affichage par `fork`, avant toute initialisation graphique. Le fils initialise la fenêtre, puis ne fait plus jamais `fork`. Il hérite du segment partagé (D24), sans `shm_open`.
- À la fin de chaque pas, le parent copie l'observation dans un tampon partagé, protégé par des sémaphores (double tampon ou lecteurs-rédacteurs). L'affichage le lit à son rythme. Les commandes passent par des champs partagés.
- **Plus de contenu SE,** puisque nous programmons nous-mêmes la synchronisation lecteur-rédacteur.
- **Plus de risques :**
  - un bug d'affichage peut corrompre la mémoire de la simulation (parade : `mprotect` en lecture seule dans le fils) ;
  - un affichage bloqué en tenant un sémaphore bloque la simulation ;
  - pas de relecture sans code d'enregistrement en plus.

**Recommandation : (A).** Couplage minimal, relecture gratuite, affichage testable sur des fichiers, et un plantage de l'affichage n'abîme pas la simulation. (B) reste possible plus tard, si tu veux montrer une synchronisation lecteurs-rédacteurs écrite à la main dans le chapitre SE.

**Format des enregistrements.** Binaire, avec des types de taille fixe (`int32_t`, `uint64_t`), un nombre magique et la version en tête du flux. C'est simple à écrire et à lire en C, et compact. Un petit outil `obs_dump` (en C) l'affiche en texte pour le débogage. Un format texte est possible aussi : plus lisible, mais plus de code d'analyse en C.

## 5. La bibliothèque graphique

| | raylib + raygui | SDL2 + SDL_ttf | GTK 4 | Dear ImGui + ImPlot |
|---|---|---|---|---|
| Langage | C | C | C | C++ |
| Dessin 2D (cases, véhicules, anneau) | très simple (`DrawRectangle`, `DrawCircle`, `DrawLine`) | simple, plus bas niveau | Cairo, plus verbeux | simple |
| Texte | police intégrée ; les accents demandent de charger une police TTF avec ses points de code (`LoadFontEx`) | SDL_ttf, UTF-8 | complet | complet |
| Boutons, curseurs, champs | raygui (un seul en-tête) | à écrire soi-même | complets | complets |
| Courbes en direct (compteurs) | à dessiner soi-même | à dessiner soi-même | à dessiner soi-même | ImPlot |
| Installation | paquet `libraylib-dev` dans les versions récentes de Debian/Ubuntu ; sur ta version, à vérifier (`apt-cache policy libraylib-dev`), sinon sources intégrées au dépôt (licence zlib) | `libsdl2-dev`, `libsdl2-ttf-dev` | `libgtk-4-dev` | sources à intégrer au dépôt, plus un moteur de rendu (SDL2 ou GLFW) |
| Apprentissage | court | moyen | long | moyen, mais demande du C++ |

**Recommandation : raylib + raygui.** Même langage que le reste du code, API minimale, dessin et texte immédiats, une seule dépendance.

Si tu veux des panneaux riches et des courbes en direct sans les dessiner à la main, l'alternative sérieuse est Dear ImGui + ImPlot. L'affichage serait alors en C++, la simulation restant en C : c'est possible, puisque ce sont deux exécutables.

Le mieux est de décider après un essai d'une demi-heure (§11).

## 6. Ce que ça change dans le code présent

| Fichier | Changement |
|---|---|
| `include/observ.h`, `src/observ.c` (nouveaux) | structures de l'observation et de la topologie ; construction à partir de `State` ; écriture et lecture du format binaire |
| `src/topo.c` (nouveau) | topologie de la route linéaire : L cellules en ligne. Remplacée plus tard par la géométrie du giratoire |
| `visu/` (nouveau) | programme d'affichage : boucle principale, dessin, panneau, commandes, lecture du tube ou d'un fichier |
| `cli.c` | `-g` : lancer l'affichage ; `-r fichier` : enregistrer les observations |
| `main.c`, `main_proc.c` | lancer `visu` (`fork` + `exec`, deux tubes) avant les véhicules ; envoyer la topologie puis une observation par pas ; lire les commandes entre deux pas ; ignorer `SIGPIPE` |
| `proc.c` | **un point à adapter :** le contrôle V12 de fin (`waitpid(-1)` doit dire « plus aucun fils ») compterait l'affichage. Récupérer l'affichage avant `proc_destroy`, ou restreindre le contrôle aux véhicules |
| `sim.c`, code des véhicules | aucun changement |
| `render.c` (terminal) | inchangé ; reste l'affichage du mode sans fenêtre |
| `makefile` | cible `visu` séparée (bibliothèque via `pkg-config`) ; `make` et `make test` ne dépendent pas de la bibliothèque graphique |

Côté Python : rien. `outils/` reste réservé aux mesures et aux figures du rapport. B1 (environnement Python) ne bloque plus l'interface : sa priorité dans `BUGS.md` passe de P1 à P2.

## 7. Ce que ça implique pour la suite

- **Géométrie du giratoire.** Le modèle aura besoin d'un graphe de cellules (successeurs, voies, zones de conflit). La couche topologie en est la forme dans le code : elle sert au modèle comme à l'affichage. Il faudra la définir mathématiquement dans le rapport avant de la coder.
- **Problème de SE.** Quand les processus se disputeront des ressources, l'observation devra dire, à chaque pas, qui occupe quoi et qui attend depuis combien de pas. Ce sont aussi les données des mesures de famine (critère C-g) : les rendre visibles revient à les rendre mesurables.
- **Piétons.** Nouveau type d'entité dans l'observation, nouveaux types de cellules (passages) dans la topologie.
- **Discipline de chaque tâche :** spec avec section « Observation et affichage », version du format augmentée si besoin, test de non-interférence toujours vert.

## 8. Ce que ça peut casser, et les parades

| Risque | Conséquence | Parade |
|---|---|---|
| Fenêtre dans un processus qui fait `fork` | blocages rares des véhicules | affichage lancé par `fork` + `exec` (§2, §4) |
| Contrôle V12 de fin | `proc_destroy` signale un fils restant (l'affichage) | récupérer l'affichage d'abord, ou restreindre le contrôle |
| Fenêtre fermée en direct | `SIGPIPE` tue le parent, les véhicules meurent (`prctl`), CSV incomplets | ignorer `SIGPIPE`, traiter `EPIPE` selon J4 |
| Affichage lent | le parent attend sur le tube ; les véhicules attendent `go` | voulu. Vérifier qu'aucune fausse panne n'est détectée : le parent n'est pas dans `wait_done` pendant cette attente |
| Pause longue | les véhicules attendent indéfiniment | sans risque : pas de délai de panne (D31), et une panne pendant la pause est détectée au pas suivant |
| Ctrl-C pendant une écriture bloquée sur le tube | écriture interrompue (`EINTR`) | relancer ou arrêter le flux, puis fin propre ; étendre V14 |
| Affichage planté | plus d'affichage | J4 ; en (A), la mémoire de la simulation n'est pas touchée |
| Simulation plantée | l'affichage lit une fin de fichier | afficher « simulation terminée » et garder la dernière image |
| Machine sans écran (tests, agent) | tests impossibles | tests sans fenêtre : la logique de `visu` (lecture du format, chronologie, passage cellule → pixels) est en fonctions C testées par `make test` |
| Installation de la bibliothèque | l'interface ne se compile pas ailleurs (chez le prof) | paquet ou sources intégrées au dépôt ; instructions dans `README.md` |
| Accents (raylib) | caractères manquants à l'écran | charger une police TTF avec ses points de code |
| Format qui évolue | anciens enregistrements illisibles | nombre magique + version ; refus explicite d'une version inconnue |
| Temps | l'interface prend sur le rapport | version minimale d'abord ; confort en hors-séries |

## 9. Validation

- **Non-interférence :** CSV identiques avec et sans `-g` / `-r`, pour `sim` et `sim_proc`.
- **D28 étendue :** enregistrements d'observations identiques entre `sim` et `sim_proc`.
- **Logique de l'affichage testée sans fenêtre** sur l'enregistrement de V5 : positions, couleurs selon la vitesse, retour en arrière.
- **Fermeture de la fenêtre, Ctrl-C, mort du parent :** aucun processus restant (comptage de T4).
- **Contrôle visuel :** capture d'écran jointe au rapport de fin de tâche (`TakeScreenshot` en raylib).
- Tout dans `make check` (B2), sauf le contrôle visuel.

## 10. Décisions à prendre

Répondre par lettres.

**J1 — Échange entre la simulation et l'affichage**
- (a) Exécutable C séparé, lancé par `fork` + `exec`, deux tubes, format binaire versionné, relecture de fichiers ← *recommandé*.
- (b) Processus forké sans `exec`, instantané en mémoire partagée.

**J2 — Bibliothèque**
- (a) raylib + raygui (C) ← *recommandé*, sous réserve de l'essai du §11.
- (b) SDL2 + SDL_ttf (C).
- (c) Dear ImGui + ImPlot (affichage en C++).
- (d) GTK 4 (C).

**J3 — Pilotage**
- (a) Commandes entre deux pas : pause, pas à pas, vitesse, arrêt. Paramètres fixés au lancement ← *recommandé*.
- (b) Paramètres modifiables pendant la simulation.

**J4 — Fenêtre fermée pendant une simulation**
- (a) La simulation continue sans affichage et finit normalement, CSV complets ← *recommandé*.
- (b) Arrêt propre, comme sur Ctrl-C.

**J5 — Statut dans le projet**
- (a) Tâche 5 du projet, sous-tâches G1 à G4 (§12). Chaque tâche future inclut sa section « Observation et affichage » ; seules les améliorations de confort sont des hors-séries ← *recommandé*.
- (b) Autre organisation : dire laquelle.

## 11. Ce que tu dois chercher ou essayer

Par ordre d'utilité :
1. **`man 2 fork` (DESCRIPTION) et `man 7 signal-safety`.** La raison du §2, à citer dans le rapport.
2. **`man 7 pipe`, `man 2 poll`, `man 2 dup2`, `man 3 exec`.** Tubes, lecture sans blocage, redirection, lancement d'un programme. Le cœur de l'option (A).
3. **Un essai d'une demi-heure avec raylib :**
   - installer la bibliothèque ;
   - compiler l'exemple « basic window » ;
   - dessiner une rangée de 30 cases et un carré qui avance ;
   - afficher « écart » avec un accent (police TTF chargée avec `LoadFontEx`).

   Si c'est fluide, J2 (a) est confirmé. Faire le même essai avec Dear ImGui si J2 (c) te tente.
4. **raygui :** les exemples de boutons et de curseurs.
5. **La séparation entre le rythme de la simulation et celui de l'affichage :** l'article « Fix Your Timestep! » (Glenn Fiedler) décrit la boucle d'affichage à pas fixe. Utile pour la vitesse de lecture et le pas à pas.
6. **`stdint.h` et la sérialisation binaire :** types de taille fixe, `fwrite`/`fread` de structures, pourquoi ajouter un nombre magique et une version.

## 12. Découpage proposé (tâche 5)

| Sous-tâche | Contenu | Résultat visible |
|---|---|---|
| G0 | essai de la bibliothèque (§11), installation, cible `visu` vide dans le `makefile` | une fenêtre s'ouvre ; décision J2 confirmée |
| G1 | couche observation et topologie, enregistrement `-r`, `obs_dump`, tests (non-interférence, D28 étendue) | `obs_dump` affiche V5 à l'identique |
| G2 | `visu` en relecture : route, véhicules colorés par vitesse, compteurs ; lecture, pause, pas à pas, vitesse, retour en arrière | V5 et une simulation de 500 pas rejouées |
| G3 | direct : `-g`, `fork` + `exec`, deux tubes, commandes, `SIGPIPE`, V12 adapté, comportement J4 | la simulation tourne dans la fenêtre ; fermeture propre |
| G4 | panneau SE minimal : processus vivants, pas courant, pannes | nombre de processus en direct |

Ensuite, chaque tâche du giratoire apporte sa part d'affichage (§3, point 7).
