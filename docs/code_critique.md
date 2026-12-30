# Code critique SE

Blocs `[CODE CRITIQUE SE]` du code, pour la soutenance. Retrouver : `grep -rn "CODE CRITIQUE SE" src/ include/`.

| Fichier | Fonction | Décision | Rôle |
|---|---|---|---|
| `src/obs/cmdbus.c` | `cmd_open` (canal de commande) | R65, D26 | Réglages en direct : tube non bloquant lu par le parent seul en début de pas |
| `src/obs/obsbus.c` | `create_segment` | D34 | Segment d'observation anonyme et isolation des véhicules |
| `src/obs/obsbus.c` | `bus_launch` | D34, D38 | Lancement du consommateur et remontée d'erreur exec via tube |
| `src/obs/obsbus.c` | `bus_publish` | D36, D38 | Publication bornée producteur-consommateur |
| `src/obs/obsbus.c` | `bus_close` | D38, B18 | Fermeture synchronisée du bus et attente sans réutilisation de PID |
| `src/obs/obsbus.c` | `tap_next` | D34, D38 | Consommation d'observations et détection de parent mort |
| `src/se/conflit.c` | `conflit_arbitrer` | D25, D26, R57, R65 | Arbitrage d'une cellule cible par le parent, entre les deux barrières |
| `src/modele/giratoire.c` | `gir_arbitrate` | D26, R24, R65, R68 | Réservation des trajets par le parent : exclusion au giratoire |
| `src/se/interrupt.c` | `on_sigint` | D37, R1 | Gestionnaire SIGINT async-signal-safe sans SA_RESTART |
| `src/se/proc.c` | `vehicle_loop` | D25, D26 | Barrière à deux phases par véhicule |
| `src/se/proc.c` | `spawn` | D23, R18 | Création d'un processus véhicule et garde-fou parent mort |
| `src/se/proc.c` | `proc_create` | D24, D25 | Segment partagé anonyme et sémaphores inter-processus |
| `src/se/proc.c` | `wait_done` | D31 | Détection de panne véhicule par tranche temporisée |
