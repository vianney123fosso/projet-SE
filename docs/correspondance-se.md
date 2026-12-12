# Correspondance trafic ↔ systèmes d'exploitation

Cœur de l'exigence 4 du prof : ramener la situation à un problème de SE.
Tout ce qui suit est une **proposition** issue de la revue du 11/12. Une ligne ne devient
un choix qu'avec une décision dans `journal.md`.

| Élément du trafic | Élément SE | Problème classique | Mécanisme POSIX envisagé | Décision |
|-------------------|------------|--------------------|--------------------------|----------|
| Véhicule | processus créé par `fork` à l'entrée | — | `fork`, `waitpid` | consigne, D23 |
| Sortie d'un véhicule | fin du processus (`_exit`), récupération par le parent | processus zombie | `waitpid` au pas de la sortie (pas de `SIGCHLD`) | D23 ; V12 |
| Cellule ou zone de conflit | ressource à accès exclusif | exclusion mutuelle | sémaphore | |
| État de la route | mémoire partagée | lecteurs/rédacteurs | `mmap(MAP_SHARED \| MAP_ANONYMOUS)` avant tout `fork` | D24 |
| Pas de temps synchrone (D13) | phase de calcul puis phase de déplacement, chacune close par une barrière pilotée par le parent | barrière | sémaphores non nommés `go[s]`, `done` (`pshared = 1`) | D25 |
| Écritures disjointes | chaque véhicule n'écrit que son emplacement et sa nouvelle vitesse ; le parent seul écrit la grille | absence de section critique : lectures pendant la phase de calcul, écritures disjointes pendant la phase de déplacement | aucun verrou par case ; l'exclusion découle de la Proposition 1 (`SPEC.md` §5.4) | D26 |
| Entrée de la route | arrivées → file → première cellule | producteur/consommateur | phase 3 : file gérée par le parent seul, pas de sémaphore | D20 ; non réalisé entre processus |
| Giratoire saturé | cycle d'attente entre véhicules | interblocage | — | |
| Priorité à l'anneau | ordre imposé d'acquisition des ressources | prévention de l'interblocage | — | |
| Passage piéton | ressource disputée par deux types de processus | exclusion entre classes, famine | sémaphores | |
| Panne d'un véhicule | fin anormale d'un processus fils (signal, code ≠ 0, fin alors qu'il est actif) | détection de panne sans délai arbitraire ; éviter le réveil perdu d'un `SIGCHLD` | `sem_timedwait` par tranches de 100 ms, puis `waitpid(WNOHANG)` ; arrêt par `SIGKILL` et `waitpid` | décision B (11/12) ; `tests/mort_vehicule.sh` |
| Mort de « simulation » | processus orphelins bloqués sur `go[s]` | orphelins | `prctl(PR_SET_PDEATHSIG, SIGKILL)` puis contrôle de `getppid()` (Linux) | R18 ; `tests/mort_parent.sh` |
| Anneau (mesure) | ensemble fixe de processus, aucun `fork` après le départ | barrière seule, sans création ni terminaison | mêmes sémaphores ; le parent compte les passages (position qui décroît) | D29 (proposée) |
| Pause, arrêt | Ctrl-C : le parent lève un indicateur, finit le pas, termine les véhicules | signaux | `sigaction` (parent), `SIG_IGN` (fils), `sem_wait` relancé sur `EINTR` | spec phase 3 ; V14 |
| Affichage | flux de données vers un processus d'affichage | tube | `pipe`, FIFO | |

## Conditions de Coffman sur un anneau saturé

| Condition | Sur le giratoire |
|-----------|------------------|
| Exclusion mutuelle | une cellule contient au plus un véhicule (D15) |
| Détention et attente | un véhicule garde sa cellule en attendant la suivante |
| Pas de préemption | on ne retire pas un véhicule de la route |
| Attente circulaire | l'anneau : chaque véhicule attend celui de devant |

À démontrer : sous quelles conditions la règle « l'entrant cède le passage » empêche le
cycle de se former, et sa limite (sorties bloquées).
