# Suivi de la revue de l'agent — tâche 5

12/12. Réponse à la demande « corriger la spec et les consignes de la tâche 5 ».

Fichiers rendus :
- `Tache_05_interface.md`, version 2 ;
- `CONSIGNES_TACHE5_2026-12-12.md`, version 2 ;
- `analyse_interface.md` et `brief_interface.md`, à placer dans `docs/` (point A4).

## 1. Tableau de suivi

| Point | Réponse | Ce qui est retenu, et pourquoi |
|---|---|---|
| A1 | accepté avec changement | Marqueur de fin distinct d'une observation. **Dans un fichier :** en-tête de 72 octets, `flags = OBS_LAST`, `count = 0`, `end_cause` = cause, `t` = dernier t écrit (−1 si aucun), autres champs à 0. **En mémoire :** hors du tampon (voir A2). Trois causes : normale, interruption, panne (panne d'un véhicule ou échec de `proc_start`). Codes de `obs_dump` : 0 complet, 1 format invalide, 2 enregistrement interrompu. Spec §3, §4 |
| A2 | accepté | Abandon de l'observation en attente dès que l'indicateur d'interruption est levé (pour le direct seulement, le fichier `-r` reste complet). Marqueur hors du tampon : `end_cause` posé, puis un `full` de plus. Distinction marqueur / observation par le compteur atomique `written`, avec la preuve au §4. `SIG_IGN` posé avant `exec`. Après Ctrl-C avec fenêtre ouverte : point P1 (option recommandée appliquée). D36 reformulée |
| A3 | accepté | Gestionnaire de `SIGINT` dans `sim`, à l'étape 1 (avant tout code de la tâche 5, pour que `check` le couvre dès le début). Test `tests/interruption_sim.sh`. D37 et §4 nuancés : seul changement de comportement sans `-g` ni `-r` |
| A4 | accepté | Les deux documents sont fournis, corrigés pour B-6 et précédés d'une note qui renvoie aux décisions. Résumé des options C1 / C2 ajouté au §1 de la spec, pour qu'elle se suffise à elle-même |
| B-1 | accepté | Champ `pad` explicite dans `ObsTopology` ; le `pad` d'`Observation` devient `end_cause`. Tailles vérifiées en compilant les structures (gcc, x86-64) : 16, 8 224, 16, 8 264 octets ; en-tête 72. Règle : toute structure mise à zéro avant d'être remplie |
| B-2 | accepté | `-g ./visu/visu` partout |
| B-3 | accepté, avec l'option | Le parent ferme le descripteur après le lancement, et marque le segment `MADV_DONTFORK` : les véhicules n'héritent ni du descripteur ni de la projection. « Code des véhicules : aucun changement » redevient exact |
| B-4 | accepté | `parent_pid` dans le segment ; le consommateur le compare à `getppid()` avant tout signal, et à chaque tranche d'attente pour détecter la disparition du parent |
| B-5 | accepté | Échec de `exec` remonté par un tube `O_CLOEXEC` (fin de fichier immédiate = succès). Erreur, code 1, avant tout véhicule. Distinct de la fin du consommateur pendant la simulation (D38) |
| B-6 | accepté | Référence corrigée : `man 2 fork`, DESCRIPTION. Justification reformulée : le parent doit rester à un seul thread ; qu'une bibliothèque graphique crée des threads est à mesurer en G0, avec `/proc/<pid>/task`. Corrigé dans D33, la spec, `code.md`, `correspondance-se.md` et les deux documents de A4 |
| B-7 | accepté | `_Atomic int64_t written` dans le segment (écrit par le parent seul). Avance = `written − read`. Invariant à chaque observation lue : 1 ≤ `written − read` ≤ K_obs. `atomic_is_lock_free` exigé au démarrage |
| B-8 | accepté | Borne corrigée : au plus K_obs observations publiées non lues ; l'état de la simulation a au plus K_obs + 1 pas d'avance sur la dernière observation lue |
| B-9 | accepté avec changement | Variable `MODE` dans le `makefile`, objets **et** exécutables dans `build/$(MODE)/`, `CFLAGS` et `LDFLAGS` transmis aux tests. Avec un seul emplacement d'exécutables, un changement de mode pourrait laisser des exécutables liés avec les objets d'un autre mode. Scripts avec `$BIN`. Les trois commandes exactes sont à l'étape 1 |
| B-10 | accepté | Build `k1` dans `build/k1-$(MODE)/` |
| B-11 | accepté | `proc_destroy` → `proc_stop_vehicles`, `proc_check_no_child`, `proc_release` ; `proc_abort` → `proc_kill_vehicles`, `proc_release`. Les deux anciennes fonctions restent comme enchaînements pour les tests existants. Ordre de fin écrit au §4 pour les causes normale, interruption, panne et échec de `proc_start` |
| B-12 | accepté | Déplacer (`git mv`), un seul exemplaire |
| C, enchaînement | accepté | Étapes 0 à 5 d'une traite, bilan par étape, arrêt seulement si la spec est fausse ou incomplète |
| C, commits | accepté, point à décider | P2 : option (a) appliquée, commits locaux par l'agent sur ordre explicite, sans pousser. Les options (b) et (c) sont décrites dans les consignes |
| C, G3 et G4 | accepté | Étapes 6 et 7 rédigées au même niveau. Seuls les appels propres à la bibliothèque restent ouverts (D41). Modules sans dépendance graphique testés par `make test` |

**Tests demandés,** tous intégrés :
- arrêt avec tampon plein et consommateur en pause : G2, test 3 ;
- panne avec `-g` : G2, test 7 ;
- programme introuvable : G2, test 8 ;
- Ctrl-C au groupe : G2, test 6 ;
- Ctrl-C sur `sim` : étape 1, plus G2, test 10 ;
- fichier tronqué : G1 ;
- consommateur terminé avec un tampon jamais plein : G2, test 5.

## 2. Vérifications faites avant de rendre

- **Spec et consignes relues l'une contre l'autre :** `makefile`, build `k1`, causes de fin, codes de `obs_dump`, options de test, ordre de fin. Les consignes renvoient à la spec pour le texte de D33 à D40, qui n'existe ainsi qu'à un endroit.
- **Prototype C du protocole,** hors du dépôt : `memfd_create`, `MADV_DONTFORK`, tube `O_CLOEXEC`, `fork` + `exec`, tampon de 4 places, `written` atomique, marqueur hors du tampon. Cas joués :
  - fin normale : marqueur lu, consommateur code 0 ;
  - interruption, tampon plein, consommateur en pause : observation abandonnée, second Ctrl-C simulé, consommateur terminé par `SIGTERM`, parent code 0 ;
  - interruption sans pause : marqueur `INTERRUPTED` lu après toutes les observations ;
  - programme introuvable : message, code 1 ;
  - parent tué : consommateur terminé avec le message « parent disparu », aucun processus restant.
- **Non prototypé :**
  - la panne d'un véhicule, qui reprend le chemin existant de D31 suivi du même marqueur ;
  - la fermeture de la fenêtre, qui reprend le chemin du consommateur tué (`waitpid(WNOHANG)`).
- **Les cinq cas de fin sont déroulés au §4 de la spec.** Toute attente se termine d'elle-même, ou par une action toujours disponible : fermer la fenêtre, ou un second Ctrl-C.

## 3. Décisions dont le texte a changé (à revalider)

| N° | Changement |
|---|---|
| D33 | raison corrigée (`man 2 fork`, DESCRIPTION ; parent à un seul thread ; threads de la bibliothèque à mesurer en G0) ; chemin `visu/visu` |
| D34 | `MADV_DONTFORK` ; descripteur fermé par le parent ; `parent_pid`, `written` atomique et cause de fin dans le segment |
| D35 | aucun remplissage caché, structures mises à zéro ; marqueur de fin ; fichier sans marqueur = enregistrement interrompu |
| D36 | reformulée : livraison complète en fonctionnement normal ; abandon de l'observation en attente sur interruption ; rien de publié sur panne ; marqueur toujours émis, hors du tampon |
| D37 | arrêt après contrôle du pid ; Ctrl-C traité de la même façon par `sim` et `sim_proc` ; le consommateur ignore `SIGINT` |
| D38 | échec du lancement : code 1 ; fin du consommateur constatée avant chaque publication et pendant l'attente |

D39 et D40 : inchangées.

## 4. Points à décider par Vianney avant de lancer l'agent

**P1 — Après la fin de la simulation, le parent attend-il la fermeture de la fenêtre ?**
- **(a)** Oui ; un Ctrl-C pendant cette attente termine l'affichage ← *recommandé, appliqué*.
- **(b)** Non : l'affichage reste orphelin, et V12 doit l'exclure.
- **(c)** Le parent ferme l'affichage à la fin : on ne voit pas l'état final.

**P2 — Commits entre les étapes de l'agent**
- **(a)** L'agent commite localement à la fin de chaque étape, sur ton ordre explicite, sans pousser ← *recommandé, appliqué*.
- **(b)** Pas de commit, liste des fichiers par étape à la fin.
- **(c)** L'agent attend ton commit entre deux étapes.
