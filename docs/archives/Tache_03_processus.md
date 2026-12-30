# Tâche 3 — un processus par véhicule

Version : 2026-12-11, validée par Vianney. Renvois et nommage corrigés le 11/12 (tâche 3 = processus, tâche 4 = critères de validation). Détection des pannes (décision B) et cas « route pleine » de V13 (décision C) ajoutés le 11/12.
Prérequis : tâche 2 terminée et validée (D18–D21, D27).

## 1. Objet

Reprendre exactement le modèle de la tâche 2 (voie unique, mêmes règles, mêmes paramètres) avec un processus par véhicule, créé par `fork` d'un processus parent « simulation » à l'entrée du véhicule et terminé à sa sortie.

Le résultat doit être identique à celui de la tâche 2 (`./sim`) pour les mêmes paramètres et la même graine. La tâche 2 sert de référence.

## 2. Décisions

### Déjà en vigueur, inchangées

D1, D4, D6, D7, D9, D12–D21, D27 : voir `journal.md` et `Tache_02_plusieurs_vehicules.md`. Le calcul d'un pas reste celui de `SPEC.md` §5.

### Nouvelles (consignées dans `journal.md` le 11/12)

- **D23 — Un processus par véhicule.** À chaque entrée, le parent initialise un emplacement de la réserve puis appelle `fork`. Le fils est le véhicule ; il vit jusqu'à sa sortie, puis se termine par `_exit`. Le parent récupère sa fin par `waitpid`.
- **D24 — Mémoire partagée.** Un seul segment `mmap(MAP_SHARED | MAP_ANONYMOUS)`, créé par le parent avant tout `fork`. Il contient les paramètres, t, la réserve de véhicules, la grille, le tableau des nouvelles vitesses, les compteurs et les sémaphores. Taille fixe : L ≤ L_MAX = 512.
- **D25 — Pas synchrone en deux phases.** Chaque pas est découpé en une phase de calcul et une phase de déplacement, séparées par une barrière pilotée par le parent avec des sémaphores POSIX non nommés (`sem_init`, `pshared = 1`). Pendant la phase de calcul, personne n'écrit ni la grille ni les positions. Pendant la phase de déplacement, personne ne lit la grille. C'est ce découpage qui réalise D13.
- **D26 — Propriétaires des écritures.** Un véhicule n'écrit que dans son emplacement (x, v, actif) et dans sa case du tableau des nouvelles vitesses. Le parent est seul à écrire la grille, t, les compteurs, le terminal et les fichiers.
- **D27 — Tirage sans état** (`journal.md` fait foi ; remplace D22). Chaque tirage est une fonction pure de (graine, id, t) : le résultat ne dépend pas de l'ordre d'exécution des processus. Utilisé tel quel.
- **D28 — Référence.** Pour mêmes paramètres et même graine, `trace.csv` et `compteurs.csv` de `./sim_proc` sont identiques octet par octet à ceux de `./sim` (tâche 2).

## 3. Mémoire partagée

Indicatif.

```c
#define L_MAX 512

typedef struct {
    long id;
    int x, v;
    int actif;
    pid_t pid;
} VehiculeP;

typedef struct {
    Parametres prm;
    long t;
    int fin;                    /* 1 : les véhicules doivent se terminer */
    VehiculeP veh[L_MAX];       /* réserve, N_MAX = L */
    int occ[L_MAX];             /* grille à t */
    int vnew[L_MAX];            /* nouvelles vitesses, une case par emplacement */
    sem_t go[L_MAX];            /* parent -> véhicule s */
    sem_t fini;                 /* véhicules -> parent */
    int file;
    long arrivees, entrees, sorties, perdues, echecs_fork;
} Partage;
```

Les fonctions `new_velocity` et `gap` de la tâche 2 sont réutilisées sans modification.

## 4. Protocole d'un pas

Parent, au pas t (n = nombre de véhicules actifs au début du pas) :

1. **Phase de calcul.** `sem_post(&go[s])` pour chaque emplacement actif s, puis n attentes de `fini` (voir « Attente de `fini` » ci-dessous).
2. **Phase de déplacement.** `sem_post(&go[s])` pour chaque emplacement actif s, puis n attentes de `fini`.
3. **Sorties.** Pour chaque emplacement actif au début du pas et inactif maintenant : `waitpid(pid, …)`, sorties + 1.
4. **Grille** reconstruite, contrôles V1–V4 si `-DVERIFS`.
5. **Arrivée** (tirage avec id = 0), file d'attente bornée : comme la tâche 2.
6. **Entrée.** Si occ[0] == −1 et file > 0 : initialiser un emplacement libre (x = 0, v = min(v_inj, écart), nouvel id), `fflush` de tous les flux ouverts, puis `fork`.
   - Échec de `fork` : emplacement remis inactif, le véhicule reste dans la file, echecs_fork + 1.
   - Succès : le parent enregistre le pid, file − 1, entrees + 1.
7. t ← t + 1, affichage et fichiers.

Véhicule (fils), emplacement s :

```
boucle :
    sem_wait(&go[s])
    si fin : _exit(0)
    vnew[s] = new_velocity(...)              // lit occ et l'état à t, tirage(graine, id, t) de D27
    sem_post(&fini)
    sem_wait(&go[s])
    x += vnew[s] ; v = vnew[s]
    si x >= L : actif = 0 ; sem_post(&fini) ; _exit(0)
    sem_post(&fini)
```

Attente de `fini` (décision B, 11/12) : `sem_timedwait` par tranches de 100 ms. À chaque tranche expirée, le parent appelle `waitpid(pid, WNOHANG)` sur chaque véhicule vivant. Une panne se constate par le statut du fils, jamais par une durée : fils tué par un signal, ou terminé avec un code ≠ 0, ou terminé alors que son emplacement est encore actif. En cas de panne : message, arrêt de tous les fils (`SIGKILL` puis `waitpid`), fin avec le code 1. Un fils sorti normalement (code 0, emplacement inactif) et récupéré pendant l'attente n'est plus attendu à l'étape 3. Sur `EINTR` (Ctrl-C), l'attente reprend : le parent ne quitte pas au milieu d'une phase, l'indicateur de SIGINT est testé entre deux pas.

Fin de simulation (après T pas ou sur SIGINT) : le parent met `fin = 1`, poste `go[s]` pour chaque actif, attend tous les fils par `waitpid`, détruit les sémaphores, libère le segment.

Points à respecter :
- Le fils appelle `prctl(PR_SET_PDEATHSIG, SIGKILL)` juste après le `fork`, puis vérifie par `getppid()` qu'il est toujours fils de « simulation » (sinon `_exit`) : le parent a pu mourir avant `prctl` (R18, propre à Linux).
- Le fils ignore SIGINT (`signal(SIGINT, SIG_IGN)` juste après le `fork`). Le parent intercepte SIGINT avec un indicateur `volatile sig_atomic_t`, testé entre deux pas, puis suit la fin normale.
- Le fils n'écrit jamais sur le terminal ni dans les fichiers, et se termine par `_exit`, jamais `exit`.
- `fflush` avant chaque `fork`, sinon les tampons de `stdout` et des CSV sont dupliqués.
- Tous les appels système sont vérifiés ; en cas d'erreur, message `perror` et fin propre.

## 5. Sorties

Identiques à la tâche 2. La ligne du terminal ajoute le nombre de processus véhicules vivants :

    t=  12 |..3...2.0..1....5...| route=5 file=1 sortis=7 perdus=0 proc=5

`trace.csv` et `compteurs.csv` gardent exactement le format de la tâche 2, lignes de `trace.csv` triées par id croissant dans chaque pas (rien de plus, pour permettre la comparaison). `echecs_fork` est affiché en fin d'exécution.

Script `compare_phases.sh` : lance `./sim` (tâche 2) et `./sim_proc` (tâche 3) avec les mêmes paramètres et la même graine, puis compare les deux `trace.csv` et les deux `compteurs.csv` avec `cmp -s` (et `diff` en cas d'écart).

## 6. Contrôles et tests

V1–V4 de la tâche 2 restent actifs dans le parent (étape 4).

- **V11 équivalence** : `compare_phases.sh` ne signale aucune différence pour L = 30, α = 0.5, p = 0.3, T = 500 et les graines 1 à 5, puis pour α = 1, v_inj = v_max.
- **V12 pas de zombie** : à chaque pas, processus vivants = véhicules actifs ; en fin d'exécution, `waitpid(-1, NULL, WNOHANG)` renvoie −1 avec `errno == ECHILD`.
- **V13 charge** : L = 500, α = 1, p = 0.2, T = 5000, en deux cas.
  - Route vide au départ. L'exécution se termine (pas d'interblocage) et V11 tient. L'entrée limite le flux : au plus 53 processus simultanés observés (R19, R36).
  - Route pleine au départ (décision C, 11/12) : `-c pleine`, 500 véhicules à l'arrêt, donc 500 processus créés au départ. Critères : l'exécution se termine ; V1–V4 et V12 tiennent (build `-DVERIFS`) ; même trace que la version séquentielle à partir de la même configuration de départ, que `./sim` sait charger (`compare_phases.sh -L 500 -c pleine -a 1 -p 0.2 -T 5000`).
- **V14 interruption** : Ctrl-C au milieu d'une exécution longue. Aucun processus non zombie restant dans le groupe de la simulation (`ps -o stat= -g "$pid" | grep -vc '^Z'`, vérifié dans `tests/v14_interruption.sh`).

## 7. Tâches de code

Ne pas commencer une tâche avant que la précédente soit validée.

| Tâche | À faire | Résultat visible | Fin |
|---|---|---|---|
| 3.1 | Segment partagé, sémaphores, un seul véhicule créé par `fork` à t = 0, protocole à deux phases, fin propre | un véhicule qui accélère, comme V6 | V6 passe, V12 passe |
| 3.2 | Entrées par `fork`, sorties par `_exit` et `waitpid`, plusieurs véhicules | flux continu, `proc` affiché | V12 passe sur T = 500 |
| 3.3 | SIGINT dans le parent, ignoré par les fils ; échecs de `fork` | arrêt propre sur Ctrl-C | V14 passe |
| 3.4 | `compare_phases.sh`, contrôles V1–V4 actifs | diff vide | V11 et V13 passent |

## 8. Avant de lancer

- Dossier : `phase1_Route_et_Vehicules/`, second exécutable `sim_proc` ; les modules de la tâche 2 (`gap`, `new_velocity`, tirage, affichage, CSV) sont réutilisés, pas recopiés.
- Vérifié le 11/12 : la tâche 1 n'utilisait pas `fork`.