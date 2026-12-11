# Correspondance trafic ↔ systèmes d'exploitation

Cœur de l'exigence 4 du prof : ramener la situation à un problème de SE.
Tout ce qui suit est une **proposition** issue de la revue du 11/12. Une ligne ne devient
un choix qu'avec une décision dans `journal.md`.

| Élément du trafic | Élément SE | Problème classique | Mécanisme POSIX envisagé | Décision |
|-------------------|------------|--------------------|--------------------------|----------|
| Véhicule | processus créé par `fork` | — | `fork`, `waitpid` | consigne |
| Sortie d'un véhicule | fin du processus, récupération par le parent | processus zombie | `SIGCHLD`, `waitpid` | |
| Cellule ou zone de conflit | ressource à accès exclusif | exclusion mutuelle | sémaphore | |
| État de la route | mémoire partagée | lecteurs/rédacteurs | `shm_open` + `mmap` | |
| Pas de temps synchrone (D13) | personne ne commence `t+1` avant que tous aient fini `t` | barrière | sémaphores | |
| Entrée de la route | arrivées → file → première cellule | producteur/consommateur | sémaphores | |
| Giratoire saturé | cycle d'attente entre véhicules | interblocage | — | |
| Priorité à l'anneau | ordre imposé d'acquisition des ressources | prévention de l'interblocage | — | |
| Passage piéton | ressource disputée par deux types de processus | exclusion entre classes, famine | sémaphores | |
| Pause, arrêt | commande envoyée aux processus | signaux | `kill`, `sigaction` | |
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
