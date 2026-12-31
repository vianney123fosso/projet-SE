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
| Case voisine demandée par deux véhicules (route à deux voies) | accès concurrent à une ressource, arbitré entre les deux barrières | exclusion mutuelle par arbitre central, ordre total | aucun verrou : le parent lit les demandes et corrige les perdants | R57, R65 |
| Ambulance et véhicules devant elle | priorité transmise à celui qui bloque | inversion et héritage de priorité (non transitif) | champ du véhicule lu par l'arbitre | R42, R50, R63 |
| Entrée de la route | arrivées → file → première cellule | producteur/consommateur | phase 3 : file gérée par le parent seul, pas de sémaphore | D20 ; non réalisé entre processus |
| Giratoire saturé | cycle d'attente entre véhicules | interblocage | — | |
| Priorité à l'anneau | ordre imposé d'acquisition des ressources | prévention de l'interblocage | — | |
| Passage piéton | ressource disputée par deux types de processus | exclusion entre classes, famine | sémaphores | |
| Panne d'un véhicule | fin anormale d'un processus fils (signal, code ≠ 0, fin alors qu'il est actif) | détection de panne sans délai arbitraire ; éviter le réveil perdu d'un `SIGCHLD` | `sem_timedwait` par tranches de 100 ms, puis `waitpid(WNOHANG)` ; arrêt par `SIGKILL` et `waitpid` | D31 ; `tests/mort_vehicule.sh` |
| Mort de « simulation » | processus orphelins bloqués sur `go[s]` | orphelins | `prctl(PR_SET_PDEATHSIG, SIGKILL)` puis contrôle de `getppid()` (Linux) | R18 ; `tests/mort_parent.sh` |
| Anneau (mesure) | ensemble fixe de processus, aucun `fork` après le départ | barrière seule, sans création ni terminaison | mêmes sémaphores ; le parent compte les passages (position qui décroît) | D29 |
| Pause, arrêt | Ctrl-C : le parent lève un indicateur, finit le pas, termine les véhicules | signaux | `sigaction` (parent), `SIG_IGN` (fils), `sem_wait` relancé sur `EINTR` | D37, spec phase 3 ; V14 |
| Affichage | processus `visu`, lancé par le parent ; le parent reste à un seul thread | sûreté après `fork` dans un programme à plusieurs threads (`man 2 fork`, DESCRIPTION) | `fork` puis `execv` ; échec de `exec` remonté par un tube `O_CLOEXEC` ; `waitid(WEXITED \| WNOWAIT)` suivi de `waitpid` (B18) | D33, D38 |
| Ressource observable | tampon circulaire de K_obs observations, dans un segment distinct de celui de la simulation ; producteur : le parent ; consommateur : `visu` | producteur/consommateur borné | `memfd_create`, `mmap`, `madvise(MADV_DONTFORK)` ; sémaphores `empty`, `full` (`pshared = 1`) ; compteur atomique `written` | D34 à D36 |
| Fin du flux | marqueur de fin hors du tampon : cause posée, puis un `full` de plus | terminaison d'un producteur/consommateur | `_Atomic` `end_cause` ; `read == written` au réveil signale le marqueur | D35, D36 |
| Commandes de l'affichage | pause, pas à pas et vitesse par le rythme de consommation ; arrêt par signal | contre-pression ; signaux | tampon plein : le parent attend `empty` par tranches de 100 ms ; arrêt : `kill(parent_pid, SIGINT)` après contrôle de `getppid()` ; le consommateur ignore `SIGINT` (`man 7 signal`, « Signal dispositions ») | D37 |
| Fermeture de l'affichage, mort du parent | fin du consommateur ; disparition du producteur | détection sans délai arbitraire | `waitpid(WNOHANG)` côté parent ; `getppid() != parent_pid` côté consommateur | D38 |
| Plusieurs consommateurs (plus tard) | affichage, enregistrement, statistiques | lecteurs/rédacteurs | — | non décidé |

## Conditions de Coffman sur un anneau saturé

| Condition | Sur le giratoire |
|-----------|------------------|
| Exclusion mutuelle | une cellule contient au plus un véhicule (D15) |
| Détention et attente | un véhicule garde sa cellule en attendant la suivante |
| Pas de préemption | on ne retire pas un véhicule de la route |
| Attente circulaire | l'anneau : chaque véhicule attend celui de devant |

À démontrer : sous quelles conditions la règle « l'entrant cède le passage » empêche le
cycle de se former, et sa limite (sorties bloquées).

## Tâche 10 (giratoire avec piétons)

| Règle du modèle | Notion SE | Problème | Mécanisme dans le code |
|---|---|---|---|
| Vague piétonne (R29) | ressource partagée entre deux classes de processus | exclusion | 2n processus de flux, `gate[]` écrit par le parent |
| G1 : S vers E seulement si E libre (R70) | acquisition de toutes les ressources d'un coup | détenir et attendre | réservation des deux moitiés |
| G2 : K <= N - 1 par voie (R70) | sémaphore à N - 1 jetons (philosophes) | attente circulaire | refus d'admission à l'arbitrage |
| Version tolérante (R71) | préemption avec retour en arrière | pas de préemption | la vague bloquée revient au trottoir |
| M_p, M_e, ell_max (R72) | quota, jeton, vieillissement | famine | compteurs du parent |
| C3 (R46) | pas de détention en attente sur la ressource partagée | détenir et attendre | vitesse réduite |

