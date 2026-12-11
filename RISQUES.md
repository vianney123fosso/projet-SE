# Registre des risques et points ouverts

Tenu par Claude à la demande de Vianney (11/12). Un point relevé n'est pas une décision :
il signale un risque, propose des options, et attend Vianney. On y revient quand la tâche
concernée arrive, si le point n'a pas été traité entre-temps.

Gravité : **haute** (blocage, résultat faux ou non reproductible), **moyenne** (incohérence
entre fichiers, test non concluant), **basse** (forme, nommage).

Statut : `ouvert`, `traité` (avec la décision ou le fichier qui le règle), `abandonné`.

## Phase 3 (processus) — relevés sur `SPEC_phase3.md` (proposée)

| ID | Point | Gravité | Tâche concernée | Options | Statut |
|---|---|---|---|---|---|
| R1 | `sem_wait` interrompu par un signal renvoie −1 avec `errno = EINTR` ; sous Linux il n'est jamais relancé, même avec `SA_RESTART` (`man 7 signal`). La règle « tout appel vérifié, erreur → fin propre » ferait quitter le parent au milieu d'un pas, avec des fils bloqués sur `go[s]`. | haute | 3.3 | relancer `sem_wait` en boucle sur `EINTR` ; tester l'indicateur SIGINT seulement entre deux pas | ouvert |
| R2 | Le gestionnaire de SIGINT doit être installé avant le premier `fork`. Sinon un Ctrl-C entre le `fork` et le `signal(SIG_IGN)` du fils le tue (comportement par défaut) et le parent attend indéfiniment `fini`. | haute | 3.1, 3.3 | installer le gestionnaire au démarrage (il est hérité par les fils) ; ou bloquer SIGINT autour du `fork` (`sigprocmask`) | ouvert |
| R3 | Un fils qui meurt anormalement (assertion, `kill`) ne poste jamais `fini` : le parent reste bloqué. | haute | 3.1 à 3.4 | (a) accepter et documenter comme bug ; (b) `sem_timedwait` puis `waitpid(WNOHANG)` ; (c) `SIGCHLD` qui poste `fini` | ouvert |
| R4 | D27 : les constantes C1, C2 ne sont pas données (règle 3 : pas de valeur inventée). | moyenne | 2.4, 3.0 | constantes publiées de splitmix64 avec source vérifiable ; ou autres, justifiées | partiellement traité (D22, 11/12) : constantes fixées ; origine des multiplicateurs 0xD1B54A32D192ED03 et 0x8CB92BA72F3D8DD7 à sourcer (R16) |
| R5 | D27 : `graine ^ id·C1 ^ t·C2` peut donner la même entrée pour deux couples (id, t) distincts, donc deux tirages identiques. | moyenne | 2.4, 3.0 | hachage en deux temps `splitmix64(splitmix64(graine ^ id·C1) ^ t)` ; ou accepter et estimer la probabilité | ouvert, gravité ramenée à basse : XOR conservé dans D22 ; une collision ne ferait que répéter un tirage |
| R6 | D27 modifie D22 et touche la tâche 2.4. Si D27 est validée après la 2.4, il faudra reprendre la 2.4 (c'est la tâche 3.0). | moyenne | 2.4 | valider D27 avant la 2.4 ; ou coder D22 puis faire la 3.0 | traité : D27 intégrée dans D22 (spec de la tâche 2, 11/12) |
| R7 | D28 (traces identiques octet par octet) suppose `trace.csv` de la tâche 2 trié par id à chaque pas. La spec de la tâche 2 ne le dit pas ; l'ordre des emplacements de la réserve n'est pas l'ordre des id. | moyenne | 2.6 | ajouter le tri par id à la 2.6 | traité : tri par id imposé (spec de la tâche 2, §7) |
| R8 | Un échec de `fork` rend V11 faux (la phase 2 ne connaît pas cet échec). | basse | 3.4 | noter comme limite de D28 ; V11 ne vaut que si `echecs_fork = 0` | ouvert |
| R9 | Renvois périmés : `SPEC_phase2.md` est devenu `Tache_02_plusieurs_vehicules.md` ; `ecart` s'appelle `gap` dans le code ; `nouvelle_vitesse` s'appelle `new_velocity` (tâche 2.2). | basse | 3.x | mettre à jour la spec de la phase 3 | ouvert : la spec de la phase 3 renvoie encore à `SPEC_phase2.md`, `ecart`, `nouvelle_vitesse` |
| R10 | Nommage « phase 3 » : dans le dépôt, la phase 1 contient les tâches 1 et 2, et `SPEC.md` §10 a déjà une tâche 3 (validation, D5). | basse | 3.x | `Tache_03_processus.md` et décaler la tâche de validation en 4 ; ou renommer les phases | ouvert |
| R11 | Emplacement du code multiprocessus : second exécutable dans `phase1_Route_et_Vehicules/` (partage des modules, §8) ou nouveau dossier. | basse | 3.1 | second exécutable `sim_proc` dans le même dossier | ouvert |
| R12 | Registres : D23 à D26 à reporter dans `docs/correspondance-se.md` (règle 8) ; C1, C2, `L_MAX` dans `docs/notations.md`. | basse | 3.x | à faire à la validation de la spec | ouvert |
| R13 | V13 lance jusqu'à 500 processus : la limite `ulimit -u` de la machine doit le permettre. | basse | 3.4 | vérifier `ulimit -u` avant V13 | ouvert |
| R14 | D22 a été redéfinie dans la spec après sa consignation dans `journal.md`, qui porte encore « splitmix64 ou xorshift ». La règle du journal interdit de réécrire une décision validée. | moyenne | journal | (a) une nouvelle décision remplace D22, qui passe « remplacée par » ; (b) réécriture exceptionnelle de D22, datée | traité : option (a), D22 remplacée par D27 (11/12) |
| R15 | La spec de la tâche 2 place maintenant V5 et V6 dans `tests/` (`make test`) ; les sous-tâches 2.2 et 2.3 les ont mis dans `main.c`. | basse | 2.4 | déplacer V5 et V6 dans `tests/` au début de la 2.4 | traité (2.4, 11/12) |
| R16 | Sources de D22 : ni le finaliseur de splitmix64 ni les deux multiplicateurs ne figurent dans `docs/sources.md`. Claude ne connaît pas l'origine des deux multiplicateurs. | moyenne | 2.4, rapport | sourcer splitmix64 (Steele, Lea, Flood 2014, à vérifier) ; justifier ou sourcer les multiplicateurs | ouvert |
| R17 | La spec de la phase 3 garde « `signal(SIGINT, SIG_IGN)` juste après le `fork` » et « tout appel vérifié → fin propre » : R1 à R3 ne sont pas traités. | haute | 3.1, 3.3 | voir R1 à R3 | ouvert |

## Tâche 2

| ID | Point | Gravité | Tâche concernée | Options | Statut |
|---|---|---|---|---|---|
| R20 | Les véhicules placés à la main (V5, V6) ne sont jamais « entrés » : V4 (`entrees = sorties + actifs`) est faux pour eux. | moyenne | 2.5 | compteur `places` à part dans V4 ; ou V4 seulement sur une route partie vide | partiellement traité : V5 et V6 dans `tests/` avec α = 0 ; traité (option 1, Vianney, 11/12) : compteur `placed`, V4 devient `entrees + placed = sorties + actifs` |
| R21 | V9 « arrivées / T proche de α » n'a pas de tolérance. Or `docs/validation.md` exige comparaison et tolérance écrites avant le test. | moyenne | 2.5 | fixer une tolérance (par exemple quelques écarts-types de la loi binomiale, √(α(1−α)/T)) | traité : critère à trois écarts-types, T = 10 000 (spec de la tâche 2, §6) |
| R22 | D22 laisse le choix entre splitmix64 et xorshift ; il faut en choisir un, avec sa source (article ou page de l'auteur) dans `docs/sources.md`. | moyenne | 2.4 | lié à R4–R6 | traité : D22 devient un tirage pur (graine, id, t) ; valeur de contrôle vérifiée le 11/12 |
| R23 | D19 : « une entrée sans emplacement libre est refusée ». `.claude/rules/code.md` interdit les retours silencieux. | basse | 2.5 | `assert` (cas déclaré impossible) plutôt qu'un refus silencieux | appliqué en 2.5 (`assert`) ; à confirmer par Vianney |
| R24 | Le champ `length` du véhicule a été retiré du code (structure du §3 de la tâche 2, `l = 1`). `docs/notations.md` cite encore `length`. | basse | — | remplacer par « — (l = 1, D12) » | ouvert |
| R25 | Affichage limité à `v_max ≤ 9` (un chiffre par case). | basse | — | suffisant tant que `v_max ≤ 9` ; contrôlé par `params_check` | ouvert |
| R27 | Ajout hors spec en 2.6 : option `-o dossier` (défaut `../donnees`) pour l'emplacement des CSV. Nécessaire pour `balayage_alpha.sh` et pour les règles du code (sorties dans `donnees/`). | basse | 2.6, 3.4 | garder et l'ajouter à la spec ; ou fichiers dans le dossier courant | gardée (Vianney, 11/12) ; à reporter au §4 de la spec de la tâche 2 |
| R26 | La spec fixe la graine en `uint64_t` et `L ≤ 512` dès la tâche 2 ; le code a `unsigned long` et `L ≥ 1` seulement. | basse | 2.4, 2.6 | aligner le code au passage | traité (2.4, 2.6) : graine `uint64_t`, L ≤ 512, message d'erreur et code 1 en ligne de commande |

## Modèle et rapport

| ID | Point | Gravité | Concerne | Options | Statut |
|---|---|---|---|---|---|
| R30 | La preuve de `SPEC.md` §5.4 (exclusion, corollaire D16) et les hypothèses H-01 à H-03 ont été écrites par Claude et ne sont pas relues. | moyenne | rapport, chapitre du modèle | relecture de Vianney | ouvert |
| R31 | L'endroit précis des règles NaSch dans `nagel1992` (page, équation) n'est pas noté (règle 2). | moyenne | rapport | lire l'article et le noter dans `docs/lectures/` | ouvert |
| R32 | `references.bib` : `barlovic1998` porte l'eprint cond-mat/9810306 (celui de `evans1999`) ; `sources.md` donne cond-mat/9804170. | moyenne | rapport | vérifier sur arXiv et corriger | ouvert |
| R33 | LaTeX n'est pas installé sur la machine : le rapport et la bibliographie n'ont jamais été compilés. | moyenne | rapport | installer `texlive` (ou compiler ailleurs) avant de rédiger | ouvert |
| R34 | La forme de l'écart pour `l > 1` (`x_m − l_m − x`) n'est pas décidée. | basse | évolution « cellules plus fines » | à décider le moment venu | ouvert |
| R36 | Observation (2.6) : avec `v_inj = 0`, l'entrée sature. Balayage L = 30, p = 0.3, T = 200, graine 7 : 82 entrées pour α = 0.5 comme pour α = 0.9, les autres arrivées vont en file puis sont perdues. Le débit d'entrée, pas α, limite alors le flux. | moyenne | rapport, choix des paramètres des figures | à étudier (capacité de l'entrée en fonction de v_inj et p) avant de tracer débit/densité | ouvert |
| R35 | H-02 (aval libre) ne tiendra plus au raccordement au giratoire : la sortie deviendra une zone de conflit. | basse | giratoire | relâcher H-02 à ce moment | ouvert |
