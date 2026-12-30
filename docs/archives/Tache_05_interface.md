# Tâche 5 — Interface graphique : spécification

Version 2 du 12/12. Emplacement : `phase1_Route_et_Vehicules/Tache_05_interface.md`.

- **Validation.** Version 2, D33 à D41, P1 option (a) et P2 option (a) validées par Vianney le 12/12 ; G3 et G4 validées le 13/12.
- **Statut.** Tâche terminée (G0 à G4, revue B16–B21 du 13/12). Les décisions D33 à D41 sont en vigueur dans `journal.md`.
- **Prérequis.** Tâches 1 à 3 validées ; T1 à T5 de `docs/archives/REVUE_CODE_2026-12-12.md` faites et commitées.

## 1. Principe et options comparées

**Options comparées le 12/12** (analyse complète : `docs/analyse_interface.md`).
- **C1 :** affichage dans un exécutable séparé, relié par un tube. Robuste, découplé, relecture facile, mais peu de contenu SE propre.
- **C2 :** processus d'affichage et ressource observable en mémoire partagée, en producteur-consommateur borné synchronisé par nous. Plus de contenu SE, mais l'affichage partage la mémoire de la simulation.
- **Écartées :**
  - fenêtre ou thread d'affichage dans le parent : le parent fait `fork` à chaque entrée et doit rester à un seul thread (§2, D33) ;
  - affichage lisant directement l'état interne de la simulation : couplage ;
  - Python : D39.
- **Coût mesuré** (machine de revue, 2 cœurs) : transmettre une observation de 6 Kio coûte 2,3 µs par un tube et 26 µs par mémoire partagée avec deux sémaphores, contre 2,3 ms pour un pas de `sim_proc` à 250 véhicules. Le transport n'est pas un enjeu de performance.

**Choix : C2, avec trois emprunts à C1.** La ressource observable est un tampon circulaire borné en mémoire partagée : le parent y dépose une observation par pas, l'affichage les consomme dans l'ordre. Les emprunts :
1. **Exécutable séparé, lancé par `fork` + `exec`.** `sim` et `sim_proc` ne lient aucune bibliothèque graphique, et l'affichage démarre comme un processus neuf.
2. **Segment séparé.** L'affichage ne voit que la ressource observable, jamais le segment de la simulation (D24). Les véhicules n'en héritent ni le descripteur ni la projection.
3. **Format unique, versionné, en mémoire et en fichier.** Le même enregistrement sert au direct, à l'enregistrement (`-r`), à la relecture et aux tests sans fenêtre.

**Commandes, sans canal de retour :**
- **pause, pas à pas, vitesse :** l'affichage règle son rythme de consommation. Tampon plein, le parent attend ;
- **arrêt :** l'affichage envoie `SIGINT` au parent, qui suit le même chemin que Ctrl-C.

## 2. Décisions

### En vigueur (version 2 validée le 12/12)

| N° | Décision |
|---|---|
| D33 | L'affichage est un processus du projet, exécutable C séparé (`visu/visu`), lancé par le parent par `fork` + `exec`, avant les véhicules. `sim` et `sim_proc` ne lient aucune bibliothèque graphique. Raison : le parent fait `fork` à chaque entrée de véhicule ; après un `fork` dans un programme à plusieurs threads, le fils ne peut appeler que des fonctions sûres vis-à-vis des signaux jusqu'à `execve` (`man 2 fork`, DESCRIPTION ; `man 7 signal-safety`). Le parent doit donc rester à un seul thread. Une bibliothèque graphique peut créer des threads (nombre à mesurer en G0) : elle ne doit pas être chargée dans le parent |
| D34 | Ressource observable : segment créé par `memfd_create`, distinct du segment de la simulation, marqué `MADV_DONTFORK` (`man 2 madvise`) pour que les véhicules n'en héritent pas la projection. Son descripteur est transmis au consommateur à travers `exec`, puis fermé par le parent. Contenu : topologie, pid du parent, compteur atomique des observations publiées, cause de fin, deux sémaphores `empty` et `full` (`pshared = 1`), tampon circulaire de K_obs observations. Linux seulement, comme `prctl` |
| D35 | Observation et marqueur de fin : structures à types de taille fixe, sans remplissage caché, mises à zéro avant d'être remplies, avec nombre magique et version. Topologie écrite une fois. Même format en mémoire et dans les fichiers (`-r`). La fin du flux est un marqueur distinct d'une observation (drapeau `OBS_LAST`, aucun véhicule, cause de fin) ; un fichier sans marqueur est un enregistrement interrompu |
| D36 | Le parent est le seul producteur (extension de D26). Il publie l'observation de t après la fin du pas : d'abord dans le fichier `-r`, puis dans le tampon, en attendant une place si besoin. En fonctionnement normal, chaque pas est livré, dans l'ordre. Sur interruption, l'observation qui attend une place est abandonnée pour le direct seulement (le fichier `-r` reste complet). Sur panne d'un véhicule, l'état du pas en cours n'est pas publié. Dans tous les cas où le parent se termine lui-même, il émet le marqueur de fin, qui n'occupe pas de place dans le tampon |
| D37 | Commandes de l'affichage : pause, pas à pas et vitesse sont réglés par son rythme de consommation. L'arrêt est un `SIGINT` envoyé au parent, après avoir vérifié que `getppid()` est bien le pid enregistré dans le segment. `sim` et `sim_proc` traitent `SIGINT` de la même façon : le pas en cours se termine, les fichiers sont complets, code 0. Le consommateur ignore `SIGINT` (disposition posée avant `exec`, conservée par `exec` : `man 7 signal`, « Signal dispositions »). Les paramètres du modèle sont fixés au lancement |
| D38 | Consommateur absent ou terminé. Échec du lancement (programme introuvable ou non exécutable) : erreur, code 1, avant tout véhicule. Fin du consommateur pendant la simulation : le parent la constate par `waitpid(WNOHANG)` avant chaque publication et pendant l'attente d'une place (tranches de 100 ms), puis cesse de publier, continue sans affichage et finit normalement, CSV et fichier `-r` complets |

### Inchangées

| N° | Décision |
|---|---|
| D39 | Langages : tout le projet est en C (C11), interface comprise ; C++ seulement si une décision le prévoit. Python sert uniquement à l'analyse des données du rapport (`outils/`), jamais au simulateur ni à l'interface |
| D40 | Emplacement : le code de la tâche 5 va dans `phase1_Route_et_Vehicules/` (`visu/`, `tools/`, sources communes dans `src/` et `include/`), sous le même `makefile`. La réorganisation du dépôt en dossiers communs à toutes les phases sera décidée avant le giratoire |
| D41 | Bibliothèque graphique : raylib 6.2 (licence zlib), liée statiquement, utilisée seulement dans `visu/`. Sources copiées dans le dépôt, avec la licence. Police : DejaVu Sans, copiée avec sa licence |

**Valeurs de travail, provisoires :**
- K_obs = 64 (`OBS_SLOTS`, redéfinissable à la compilation) ;
- M_obs = 1 000 observations gardées par `visu` pour revenir en arrière, à revoir en G4 ;
- tranches d'attente de 100 ms, comme en D31.

**Non retenus pour l'instant :** threads dans `visu`, mode « pleine vitesse » (dernier état, pas sautés), plusieurs consommateurs.

## 3. Format (D35)

Les tailles indiquées sont celles de Linux x86-64 avec gcc ; elles sont vérifiées par `static_assert`. Toute structure est mise à zéro (`memset`) avant d'être remplie.

```c
#define OBS_MAGIC   0x3153424Fu   /* "OBS1" en mémoire, petit-boutiste */
#define OBS_VERSION 1

enum { CELL_ROAD = 0, CELL_RING = 1 };                  /* types de cellule, version 1 */
enum { OBS_LAST = 1 };                                   /* drapeau du marqueur de fin */
enum { OBS_END_NONE = 0, OBS_END_NORMAL = 1,             /* causes de fin */
       OBS_END_INTERRUPTED = 2, OBS_END_FAULT = 3 };

typedef struct {
    float x, y;          /* coordonnées de dessin, en unités de cellule */
    int32_t kind;        /* CELL_ROAD, CELL_RING */
    int32_t next;        /* cellule suivante, −1 si sortie */
} ObsCell;               /* 16 octets */

typedef struct {
    uint32_t magic, version;
    int32_t cell_count, v_max, ring;
    int32_t pad;         /* 0 ; rend explicite le remplissage avant seed */
    uint64_t seed;
    ObsCell cells[ROAD_LENGTH_MAX];   /* cellules au-delà de cell_count : à zéro */
} ObsTopology;           /* 8 224 octets */

typedef struct {
    int64_t id;
    int32_t cell, v;
} ObsVehicle;            /* 16 octets */

typedef struct {
    int64_t t;
    int64_t arrivals, entries, exits, lost, passages;
    int32_t queue, active;
    int32_t processes;   /* processus véhicules vivants ; 0 pour sim */
    int32_t flags;       /* OBS_LAST dans le marqueur de fin, 0 sinon */
    int32_t count;       /* véhicules décrits */
    int32_t end_cause;   /* cause dans le marqueur de fin, 0 sinon */
    ObsVehicle vehicles[ROAD_LENGTH_MAX];   /* triés par id croissant */
} Observation;           /* 8 264 octets ; en-tête = offsetof(Observation, vehicles) = 72 */
```

**Fichier `.obs`, dans l'ordre :**
1. la `ObsTopology` complète (8 224 octets) ;
2. pour chaque observation : l'en-tête de 72 octets, puis `count` × 16 octets ;
3. le marqueur de fin : un en-tête de 72 octets avec `flags = OBS_LAST`, `count = 0`, `end_cause` = la cause, `t` = le dernier t écrit dans le fichier (−1 si aucun), tous les autres champs à 0.

**Topologie, version 1 :**
- route : cellule i en (i, 0), `kind = CELL_ROAD`, `next = i + 1`, −1 pour la dernière ;
- anneau : cellule i en (r cos θ_i, r sin θ_i), avec r = L / (2π) et θ_i = 2πi / L, `kind = CELL_RING`, `next = (i + 1) mod L`.

**Lecture d'un fichier, codes de retour de `obs_dump` :**
- **0 :** fichier complet, terminé par le marqueur, quelle que soit la cause de fin.
- **1 :** format invalide. Nombre magique ou version inconnus, `count` hors de [0, `cell_count`], t qui ne croît pas de 1, ou données après le marqueur.
- **2 :** enregistrement interrompu. Fin de fichier avant le marqueur, ou observation coupée. Le contenu lu est affiché, suivi du message « enregistrement interrompu ».

**Documentation :** `docs/format_observation.md` décrit le format et la disposition du segment (§4). La version augmente à chaque changement.

## 4. Segment et protocole (D34, D36, D37, D38)

```c
#ifndef OBS_SLOTS
#define OBS_SLOTS 64   /* K_obs, provisoire ; 1 dans le build de test « k1 » */
#endif

typedef struct {
    ObsTopology topo;
    pid_t parent_pid;              /* pid du producteur, écrit avant le lancement */
    int32_t pad;
    _Atomic int64_t written;       /* observations publiées ; écrit par le parent seul */
    _Atomic int32_t end_cause;     /* OBS_END_NONE tant que la simulation tourne */
    int32_t pad2;
    int64_t end_t;                 /* dernier t publié dans le tampon, −1 si aucun */
    sem_t empty;                   /* places libres, initialisé à K_obs */
    sem_t full;                    /* observations publiées + marqueur, initialisé à 0 */
    Observation ring[OBS_SLOTS];
} ObsShared;
```

`atomic_is_lock_free` doit être vrai pour `written` et `end_cause`. Sinon : erreur au démarrage, code 1. Les fichiers ouverts par le parent (`trace.csv`, `compteurs.csv` et `-r`) portent `FD_CLOEXEC` (mode `e` de `fopen`, B16) : le consommateur n'en hérite pas. Le consommateur vérifie que la taille du segment correspond à `sizeof(ObsShared)` (refuse une autre valeur de `OBS_SLOTS`).

### Producteur : le parent, dans `sim` et `sim_proc`

**Lancement (`-g programme`), avant les véhicules :**
1. `memfd_create` (sans `MFD_CLOEXEC`), `ftruncate`, `mmap`, `madvise(MADV_DONTFORK)` ;
2. topologie, `parent_pid`, `written = 0`, `end_cause = OBS_END_NONE`, `end_t = −1`, sémaphores ;
3. tube de contrôle `pipe2(O_CLOEXEC)` ;
4. `fflush(NULL)`, puis `fork`. Dans le fils : `signal(SIGINT, SIG_IGN)`, `execv(programme, {programme, "--fd", N, "--dossier", D})`. Si `execv` échoue, le fils écrit `errno` dans le tube, puis `_exit(127)` ;
5. dans le parent : fermer l'extrémité d'écriture du tube, puis lire. Fin de fichier immédiate : `exec` a réussi. Un `errno` reçu : message `erreur : impossible de lancer <programme> : <strerror>`, `waitpid` du fils, libération, code 1 ;
6. fermer le descripteur du segment : la projection reste valide.

**Publication de l'observation de t** (à t = 0, puis après chaque pas) :
1. construire l'observation (`memset` à 0, puis remplissage) ;
2. si `-r` : l'écrire dans le fichier ;
3. si le consommateur est rattaché :
   - `waitpid(consommateur, WNOHANG)` : s'il est terminé, le détacher (D38), écrire `affichage terminé : la simulation continue` sur la sortie d'erreur, ne rien publier ;
   - sinon, attendre `empty` par tranches de 100 ms (`sem_timedwait`). À chaque tranche expirée ou interrompue (`EINTR`) :
     - si l'indicateur d'interruption est levé : abandonner cette observation pour le direct (D36) et sortir ;
     - si le consommateur est terminé : le détacher et sortir ;
   - place obtenue : copier dans `ring[written mod K_obs]`, incrémenter `written`, mettre `end_t = t`, poster `full`.

**Fin**, dans tous les cas où le parent se termine lui-même. Causes : `OBS_END_NORMAL` (T pas faits), `OBS_END_INTERRUPTED` (Ctrl-C ou arrêt depuis l'affichage), `OBS_END_FAULT` (panne d'un véhicule, ou échec de `proc_start`).
1. **Véhicules** (`sim_proc`). Fin normale ou interruption : `proc_stop_vehicles` (indicateur `finish`, `go`, récupération). Panne ou échec au démarrage : `proc_kill_vehicles` (`SIGKILL`, récupération).
2. **Fichiers de sortie :** fermer les CSV (complets même si la fenêtre reste ouverte longtemps) et le fichier `-r` (avec marqueur de fin, §3).
3. **Consommateur encore rattaché :** `end_cause = cause`, puis poster `full` une fois de plus. Le marqueur n'occupe pas de place : un sémaphore n'a pas de borne utile ici (`SEM_VALUE_MAX`).
4. **Attente du consommateur :** `interrupt_term_pid` est posé puis `waitid(P_PID, ..., WEXITED | WNOWAIT)` attend la fin du consommateur (relancé sur `EINTR`). Un `SIGINT` pendant cette attente envoie `SIGTERM` au consommateur depuis le gestionnaire de signal (P1, option (a)). `interrupt_term_pid` est remis à 0 avant le `waitpid` final, afin qu'un `SIGTERM` ne puisse jamais viser un pid réattribué (B18).
5. **`sim_proc` :** contrôle V12 (`proc_check_no_child`), puis `proc_release`.
6. **Code de retour :** 0 pour une fin normale ou une interruption, 1 pour une panne ou un échec au démarrage.

### Consommateur : `obs_dump` en mode direct, puis `visu`

**Démarrage :**
- lire `--fd N --dossier D` ;
- `fstat`, `mmap`, fermer le descripteur ;
- vérifier le nombre magique et la version (sinon : message, code 1) ;
- `read = 0`.

**Boucle :**
1. Attendre `full` :
   - `obs_dump` : `sem_timedwait` par tranches de 100 ms ;
   - `visu` : `sem_trywait` à chaque image, ou un court `sem_timedwait`.
2. À chaque tranche expirée ou interrompue : si `getppid() != parent_pid`, le parent a disparu.
   - `obs_dump` : ferme `D/direct.obs` sans marqueur, écrit `parent disparu : enregistrement interrompu`, code 2.
   - `visu` : affiche « simulation interrompue (parent disparu) » et attend la fermeture de la fenêtre.
3. Réveillé : lire `w = written`.
   - Si `read < w` : copier `ring[read mod K_obs]`, `read++`, poster `empty`, traiter l'observation.
   - Sinon : c'est le marqueur. Lire `end_cause` (jamais `OBS_END_NONE`) et `end_t`, traiter la fin. `obs_dump` écrit le marqueur dans `D/direct.obs` et se termine avec le code 0 ; `visu` affiche « terminée », « interrompue » ou « panne » et attend la fermeture de la fenêtre.

**Pourquoi le marqueur ne se confond jamais avec une observation.** Le parent incrémente `written` avant de poster `full`. Un réveil dû à une observation trouve donc toujours `read < written`. Trouver `read == written` au réveil signifie que ce réveil vient du dernier `full`, posté après `end_cause`. Le nombre total de `full` postés est `written + 1`, et le consommateur fait exactement autant d'attentes réussies.

**Invariants, en `-DVERIFS`, côté consommateur :**
- t croît de 1 entre deux observations lues ;
- à chaque observation lue : 1 ≤ `written` − `read` ≤ K_obs.

**Borne d'avance.** Au plus K_obs observations sont publiées sans avoir été lues. L'état de la simulation peut avoir un pas de plus, celui dont l'observation attend une place : au plus K_obs + 1 pas d'avance sur la dernière observation lue. `visu` affiche l'avance `written − read`.

**Commandes de `visu` :**
- rythme de consommation (pause, pas à pas, vitesse) ;
- bouton arrêt : `if (getppid() == parent_pid) kill(parent_pid, SIGINT);`.

**Sans `-g` ni `-r` :** aucun segment, aucun fichier, sorties identiques à aujourd'hui. Seul changement de comportement : Ctrl-C sur `sim` (D37).

### Les cinq cas de fin

Dans chaque cas, toute attente se termine d'elle-même ou par une action toujours disponible pour l'utilisateur : fermer la fenêtre, ou faire un second Ctrl-C.

| Cas | Parent | Véhicules | Consommateur |
|---|---|---|---|
| **Fin normale** | publie t = T, arrête les véhicules, marqueur `NORMAL`, attend le consommateur, V12, code 0 | reçoivent `finish`, se terminent | `obs_dump` : vide le tampon, lit le marqueur, code 0. `visu` : « terminée », se termine quand l'utilisateur ferme la fenêtre (ou au second Ctrl-C, par `SIGTERM`) |
| **Ctrl-C, tampon plein, affichage en pause** | si l'interruption arrive pendant le calcul d'un pas, il le termine, puis voit l'indicateur pendant l'attente de place et abandonne l'observation ; arrête les véhicules ; marqueur `INTERRUPTED` sans place libre ; attend le consommateur ; second Ctrl-C : `SIGTERM` au consommateur ; V12, code 0 | ignorent `SIGINT` ; se terminent sur `finish` | ignore `SIGINT`. À la reprise : lit les observations restantes, puis le marqueur. En pause prolongée : terminé par le second Ctrl-C |
| **Panne d'un véhicule** | `proc_step` renvoie −1 ; rien n'est publié pour ce pas ; `proc_kill_vehicles` ; marqueur `FAULT` ; attend le consommateur ; V12, code 1 | tués et récupérés | lit les observations restantes, puis le marqueur. `obs_dump` : code 0. `visu` : « panne », fermeture par l'utilisateur |
| **Fenêtre fermée en cours de route** | constate la fin du consommateur à la publication suivante (ou pendant l'attente de place), le détache, continue ; fin sans marqueur ni attente ; code 0 | inchangés | terminé |
| **Mort du parent** (`SIGKILL`) | — | tués par `prctl(PR_SET_PDEATHSIG)` | voit `getppid() != parent_pid` à la tranche suivante. `obs_dump` : code 2, fichier sans marqueur. `visu` : « parent disparu », fermeture par l'utilisateur |

## 5. Ligne de commande

Pour `sim` et `sim_proc` :
- **`-r fichier` :** enregistrer les observations dans un fichier `.obs`. Indépendant de `-g`.
- **`-g programme` :** lancer `programme --fd N --dossier D` comme consommateur, D étant le dossier de sortie (`-o`).
  - usage normal : `-g ./visu/visu` ;
  - tests : `-g ./obs_dump`.
- **Ctrl-C :** fin du pas en cours, fichiers complets, code 0, pour `sim` comme pour `sim_proc` (D37).

## 6. Ce qui change dans le code

| Fichier | Changement |
|---|---|
| `include/observ.h`, `src/observ.c` | structures du §3, `static_assert` sur les tailles ; construction d'une observation à partir de `State` ; écriture et lecture `.obs`, marqueur de fin |
| `src/topo.c` | topologie de la route et de l'anneau (§3). Remplacée plus tard par la géométrie du giratoire |
| `include/obsbus.h`, `src/obsbus.c` | segment, lancement du consommateur, publication, fin, attente du consommateur (§4) ; côté consommateur : rattachement et lecture. Aucune dépendance graphique |
| `tools/obs_dump.c` | lecture de fichier (§3) ; `--modele` (champs du modèle seulement, sans `processes`) ; mode direct (`--fd N --dossier D`) avec les options de test `--lent`, `--pause-apres N`, `--quitter-apres N` |
| `visu/` | programme d'affichage (G3, G4) ; seul code qui dépend de la bibliothèque graphique |
| `cli.c` | options `-r` et `-g` |
| `main.c` | gestionnaire de `SIGINT` (même code que `main_proc.c`) et test entre deux pas ; observation et consommateur |
| `main_proc.c` | observation et consommateur ; ordre de fin du §4 |
| `include/proc.h`, `src/proc.c` | `proc_destroy` découpé en `proc_stop_vehicles`, `proc_check_no_child` (V12) et `proc_release` ; `proc_abort` découpé en `proc_kill_vehicles` et `proc_release`. `proc_destroy` et `proc_abort` restent, comme enchaînements de ces fonctions, pour les usages sans consommateur (tests) |
| `makefile` | variable `MODE` (`normal`, `verifs`, `debug`), un dossier d'objets par mode (`build/$(MODE)/`), `CFLAGS` et `LDFLAGS` transmis à toutes les cibles, tests compris ; cible `check` ; build de test `k1` (`-DOBS_SLOTS=1`, objets et exécutables dans `build/k1/$(MODE)/`) ; cible `obs_dump` dans `all` ; cible `visu` séparée, hors de `all`, `test` et `check` |
| `sim.c`, code des véhicules | aucun changement |

## 7. Sous-tâches

Le détail des étapes et les tests sont dans `docs/archives/CONSIGNES_TACHE5_2026-12-12.md` (version 2).

| Sous-tâche | Contenu | Bibliothèque graphique |
|---|---|---|
| G0 | essai de la bibliothèque par Vianney, hors du dépôt ; nombre de threads créés par la bibliothèque ; décision D41 | oui, hors du dépôt |
| G1 | observation, topologie, `-r`, `obs_dump` en lecture de fichier | non |
| G2 | ressource observable, `-g`, fin et attente du consommateur, découpage de `proc.c` | non |
| G3 | `visu fichier.obs` : relecture | oui |
| G4 | `visu` en direct | oui |

## 8. Section à ajouter aux specs des tâches suivantes

Chaque spec future (deux voies, giratoire, piétons, zones de conflit) contient une section « Observation et affichage » :
- les champs ajoutés à l'observation ou à la topologie, et la nouvelle version du format ;
- ce qui est dessiné ;
- les tests de non-interférence et d'équivalence mis à jour.

Le résultat visuel fait partie du critère de fin de la tâche. Les améliorations de confort sont des hors-séries.

## 9. Décisions prises sur les points P1 et P2

**P1 — Après la fin de la simulation, quelle que soit la cause, le parent attend-il la fermeture de la fenêtre ?**
- **(a) Retenu (12/12).** Oui. Pendant cette attente, un Ctrl-C termine l'affichage (`SIGTERM`). L'utilisateur voit l'état final ; le terminal rend la main à la fermeture ; V12 reste strict (aucun fils restant).

**P2 — Commits entre les étapes de l'agent** : option (a) retenue le 12/12 (voir `docs/archives/CONSIGNES_TACHE5_2026-12-12.md`).

**Valeurs gardées après G4 :** K_obs = 64, M_obs = 1 000.