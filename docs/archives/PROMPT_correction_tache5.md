# Demande : corriger la spec et les consignes de la tâche 5

Tu as rédigé `Tache_05_interface.md` (spec) et `CONSIGNES_TACHE5_2026-12-12.md` (consignes pour Claude Code), dans le projet de simulation de trafic en C : un processus par véhicule, créé par `fork` ; `sim` est la version séquentielle, `sim_proc` la version multiprocessus. Avant de coder, Claude Code a comparé ces deux fichiers au code réel (dépôt au commit `1acfaa1`, plus les modifications du 12/12). L'architecture est bonne, mais certains points bloquent la réalisation.

**Ta tâche :** corriger les deux fichiers pour qu'ils puissent être exécutés sans nouvelle question. Les fichiers à joindre à cette demande sont ces deux documents.

## Ce qui ne change pas

- L'affichage est un exécutable C séparé, lancé par `fork` + `exec` ; `sim` et `sim_proc` ne lient aucune bibliothèque graphique.
- Les observations passent par un tampon circulaire borné, dans un segment distinct, avec deux sémaphores. Le parent est le seul producteur.
- Le format est le même en mémoire et en fichier. Sans `-r` ni `-g`, le comportement est inchangé.
- L'ordre reste G0 (Vianney), G1, G2, puis G3 et G4 après le choix de la bibliothèque.
- Les règles du modèle ne sont pas touchées (en particulier D20 et D21).

Pour chaque point ci-dessous, une solution est proposée. Tu peux en retenir une autre si tu la justifies et si elle règle tous les cas cités.

## A. Points bloquants

### A1. La fin du flux d'observations

**Problème.**
- La spec (§4) demande de publier une observation `OBS_LAST` en plus à la fin. Les consignes (étape 3) demandent de marquer `OBS_LAST` sur l'observation du dernier pas. Les deux se contredisent.
- Avec Ctrl-C, `sim_proc` teste l'interruption entre deux pas. L'observation de t peut donc être déjà publiée quand on apprend que c'était la dernière.
- La republier avec `OBS_LAST` viole l'invariant « t croît de 1 entre deux observations lues ».
- Après la panne d'un véhicule (D31, `proc_step` renvoie −1, puis `proc_abort`), rien n'est prévu. Si le parent attend le consommateur, qui attend `OBS_LAST`, les deux se bloquent. L'état est alors au milieu d'un pas : il ne faut pas le publier.

**Solution proposée.** Un marqueur de fin distinct d'une observation : un en-tête sans véhicule (`count = 0`, drapeau `OBS_LAST`), exclu de l'invariant sur t. Il est émis dans tous les cas où le parent se termine lui-même : fin normale, Ctrl-C, panne. Dans un fichier `.obs`, l'absence de marqueur signifie « enregistrement interrompu » ; `obs_dump` le signale.

**À préciser :** la valeur de chaque champ du marqueur, l'ajout ou non de la cause de la fin (normale, interruption, panne), le code de retour de `obs_dump` sur un fichier tronqué.

### A2. L'arrêt quand le tampon est plein

**Problème.**
- En pause, l'affichage ne consomme plus : le tampon se remplit et le parent attend `empty`. Si l'utilisateur clique sur « arrêt » ou fait Ctrl-C, l'attente est interrompue, puis reprend. Le consommateur est vivant, donc D38 ne s'applique pas : la simulation ne s'arrête jamais.
- Le marqueur de fin demanderait lui aussi une place libre.
- Ctrl-C dans un terminal envoie `SIGINT` à tout le groupe de processus, donc aussi au consommateur, qui serait tué par défaut.

**Solution proposée.**
1. Le parent cesse d'attendre `empty` dès que l'indicateur d'interruption est levé. L'observation en attente est abandonnée pour le direct seulement ; les CSV et le fichier `-r` restent complets.
2. Le marqueur de fin n'occupe pas d'emplacement du tampon. Il est écrit dans un champ séparé du segment, puis le parent poste `full` une fois de plus. Le consommateur lit d'abord toutes les observations restantes ; réveillé sans observation à lire, il lit le marqueur.
3. Le fils met `SIGINT` à `SIG_IGN` avant `exec` (cette disposition est conservée par `exec`, `man 7 signal`).

**À préciser :**
- la façon dont le consommateur distingue « observation disponible » et « marqueur de fin » (par exemple un compteur `écrites` dans le segment) ;
- le comportement après Ctrl-C quand la fenêtre reste ouverte : le parent attend-il sa fermeture ?
- la reformulation de D36 (« chaque pas est livré, dans l'ordre »), qui n'est plus exacte en cas d'interruption.

### A3. `sim` ne gère pas `SIGINT`

**Problème.** D37 dit que l'arrêt suit « le chemin déjà testé de Ctrl-C (V14) ». Ce chemin n'existe que dans `sim_proc`. Essai fait le 12/12 : sur `SIGINT`, `sim_proc` finit avec le code 0 et une trace complète ; `sim` est tué par le signal et sa trace est coupée en pleine ligne.

**Solution proposée.** Ajouter à `sim` le même gestionnaire et le même test entre deux pas. Cela modifie `main.c` et le comportement de `sim` même sans `-g` : la phrase « le comportement actuel est inchangé » est à nuancer. Ajouter un test Ctrl-C pour `sim`, avec et sans `-g`.

**À préciser :** dans quelle étape faire ce changement.

### A4. Documents cités mais absents

`BRIEF_interface.md` et `ANALYSE_options_interface.md` ne sont pas sur la machine de Vianney, alors que le journal doit citer le second comme justification de D33 à D40.

**À faire :** fournir leur contenu complet si tu l'as. Sinon, retirer toutes les références et écrire dans la spec un court résumé des options comparées (C1, C2) et des raisons du choix. Ne reconstitue pas une analyse que tu n'as plus.

## B. Erreurs à corriger

| N° | Problème constaté | Correction proposée |
|---|---|---|
| B-1 | `ObsTopology` : 4 octets de remplissage cachés entre `ring` (fin à l'octet 20) et `seed` (octet 24). Ils ne sont pas initialisés explicitement, alors que les fichiers sont comparés octet par octet. Tailles mesurées : `ObsTopology` 8 224 octets, `Observation` 8 264 | ajouter un champ `pad` mis à 0 ; donner les tailles attendues par `static_assert` |
| B-2 | `-g ./visu` désigne le dossier `visu/`, et non le programme | écrire `-g ./visu/visu` partout |
| B-3 | La spec (§6) dit « code des véhicules : aucun changement », mais le §4 demande que chaque véhicule ferme le descripteur | le parent ferme le descripteur juste après avoir lancé le consommateur : sa projection `mmap` reste valide, et les véhicules n'héritent plus du descripteur. Option : `madvise(MADV_DONTFORK)` pour qu'ils n'héritent pas non plus de la projection |
| B-4 | `kill(getppid(), SIGINT)` : si le parent est déjà mort, `getppid()` peut désigner `systemd --user`, qui traite `SIGINT` comme `SIGTERM` (`man 1 systemd`) : la session de l'utilisateur pourrait se fermer. De plus, si le parent meurt avant le premier appel à `getppid()`, le consommateur ne voit aucun changement | écrire le pid du parent dans le segment ; le consommateur compare `getppid()` à ce pid avant tout envoi de signal et pour détecter la disparition du parent |
| B-5 | Programme de `-g` introuvable : d'après D38, la simulation continue sans affichage et sans message | erreur au lancement, code 1 ; distinguer ce cas d'une fermeture normale de la fenêtre |
| B-6 | `man 2 fork`, NOTES : le passage est dans DESCRIPTION. Il dit qu'après un `fork` dans un programme à plusieurs threads, le fils ne peut appeler que des fonctions sûres vis-à-vis des signaux jusqu'à `execve`. Il ne parle pas de bibliothèques graphiques | corriger la référence et la justification dans D33, la spec, et les textes destinés à `code.md` et à `correspondance-se.md` |
| B-7 | Invariant « 0 ≤ écrites − lues ≤ K_obs » et panneau SE (G4) : aucun champ de `ObsShared` ne donne cette valeur au consommateur | dire d'où elle vient : `sem_getvalue(&full)` ou un compteur dans le segment, en tenant compte du marqueur de fin |
| B-8 | « Jamais plus de K_obs pas d'avance » : le parent calcule un pas de plus avant d'attendre une place. L'état peut donc avoir K_obs + 1 pas d'avance sur la dernière observation lue | corriger la borne, ou préciser qu'elle porte sur les observations publiées |
| B-9 | « `make check` dans les trois builds » : après `make debug`, `make test` échoue à l'édition de liens, car les options ASan/UBSan ne sont pas transmises aux tests (vérifié le 12/12) | dans l'étape 1, demander que les trois builds puissent lancer `check` avec leurs propres options, et donner les commandes exactes |
| B-10 | Build de test `-DOBS_SLOTS=1` : il partagerait les fichiers objets du build normal | demander un dossier d'objets et des exécutables séparés |
| B-11 | `proc_destroy` termine les véhicules, contrôle V12 et libère le segment dans une seule fonction ; le consommateur doit être récupéré entre les deux | dire comment découper la fonction, et quel est l'ordre de fin dans `proc_abort` et quand le démarrage échoue (`proc_start`) |
| B-12 | Étape 2.1 : copier la spec laisse deux exemplaires, à la racine et dans `phase1_Route_et_Vehicules/` | déplacer le fichier |

## C. Décisions d'organisation à intégrer

- **Enchaînement.** Vianney veut que Claude Code termine les étapes 1 à 4 d'une traite, avec le même niveau d'exigence et un bilan par étape. Remplacer « ne pas commencer une étape avant que Vianney ait validé la précédente ». Claude Code s'arrête seulement si la spec est fausse ou incomplète.
- **Commits.** Ils restent faits par Vianney, ou par Claude Code sur son ordre explicite, et rien n'est poussé. Les commits de T1 à T5 sont prêts mais pas encore faits : garder l'étape 0, qui les exige. Dire ce que Claude Code doit faire entre deux étapes si le commit de l'étape précédente n'est pas encore fait.
- **G3 et G4.** Ces sous-tâches font partie de la tâche 5, mais les consignes actuelles s'arrêtent à G2. Rédiger aussi leurs consignes (étapes 6 et 7, par exemple), au même niveau de détail, en laissant ouvert uniquement ce qui dépend de la bibliothèque choisie en G0. Elles ne commencent qu'après D41.

## Tests à ajouter

En plus de ceux déjà prévus :
- arrêt pendant que le tampon est plein et le consommateur en pause ;
- panne d'un véhicule avec `-g` : fin propre, aucun processus restant ;
- `-g` avec un programme introuvable ;
- Ctrl-C envoyé à tout le groupe : `direct.obs` lisible, terminé par le marqueur de fin ;
- Ctrl-C sur `sim` : CSV complets ;
- fichier `.obs` tronqué ;
- consommateur terminé avant la fin de la simulation, avec un tampon jamais plein.

## Ce que tu dois rendre

1. **`Tache_05_interface.md`**, version 2, en entier.
2. **`CONSIGNES_TACHE5_2026-12-12.md`**, version 2, en entier. Les textes à reporter dans `journal.md`, `SPEC.md`, `CLAUDE.md`, `code.md`, `correspondance-se.md`, `notations.md`, `RISQUES.md` et `.gitignore` y figurent mot pour mot, accordés avec la spec.
3. **Les documents du point A4**, si tu les as.
4. **Un tableau de suivi :** pour chaque point (A1 à A4, B-1 à B-12, C), « accepté », « accepté avec changement » ou « refusé », avec la raison.
5. **La liste des décisions D33 à D40 dont le texte a changé**, pour que Vianney les valide.

Contraintes de rédaction :
- français sobre, identifiants du code en anglais ;
- aucune source ni valeur inventée ; une valeur provisoire est marquée comme telle ;
- une page de manuel se cite avec sa section exacte ;
- si un point reste à décider par Vianney, le mettre dans une liste à part, avec les options et leurs conséquences, au lieu de choisir à sa place.

Avant de rendre, vérifie que les deux fichiers ne se contredisent pas, et déroule le protocole sur ces cinq cas : fin normale, Ctrl-C avec un tampon plein, panne d'un véhicule, fermeture de la fenêtre, mort du parent. Dans chacun, aucun processus ne doit attendre sans fin.
