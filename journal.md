# Journal de bord — projet SE, simulation d'un giratoire

Reprise à zéro, 2026-12-06. Une entrée par décision, rien n'est figé tant que Vianney ne l'a pas validé.

Une décision validée ne se réécrit pas : une nouvelle décision la remplace, et l'ancienne passe au statut « remplacée par Dxx » ou « abandonnée ».

## Cadre
- Livrables : rapport (prioritaire) et code.
- Les modèles sont construits par nous, chaque choix est documenté et justifié.
- Mathématiques en `n` voies, graphes et simulations avec `n = 4`.
- Départ : route simple à une voie ; deux voies une fois les éléments de base terminés (D17), puis extension progressive.
- Le giratoire est circulaire ; pour l'instant on ne traite que la route.

## Décisions
| N° | Décision | Date | Justification | Statut |
|---|---|---|---|---|
| D1 | La route est un espace discret de cellules de taille fixe, linéaire, non circulaire | 06/12 | choix de Vianney | en vigueur |
| D2 | Le véhicule est un point caractérisé par position, vitesse, accélération et destination ; on ajoutera des paramètres si le besoin se fait sentir | 06/12 | choix de Vianney | remplacée par D14 |
| D3 | Règles primaires : (1) pas de collision, deux véhicules ne sont jamais dans la même cellule au même instant ; (2) vitesse et accélération bornées, il existe une vitesse maximale | 06/12 | choix de Vianney | remplacée par D15 |
| D4 | Ordre de calcul de Nagel-Schreckenberg : accélération, décélération (sécurité), facteur aléatoire, nouvelle position | 06/12 | choix de Vianney ; justification de l'ordre à écrire nous-mêmes | en vigueur |
| D5 | Critères de validation : à définir à partir de la discussion en annexe (non-tautologie, discrimination, empirique) | 06/12 | à détailler | ouverte, en discussion |
| D6 | Accélération fixée à 1 cellule par pas pour l'instant | 06/12 | choix de Vianney | en vigueur |
| D7 | Décélération non bornée : freinage libre comme dans NaSch | 06/12 | choix de Vianney. Limite à garder : un véhicule peut passer de `vmax` à 0 en un pas, ce que la réalité ne permet pas | en vigueur |
| D8 | Un véhicule ne saute plusieurs cellules que si toutes sont libres | 06/12 | choix de Vianney. À préciser : libres à quel instant (voir D13) | remplacée par D16 |
| D9 | Route ouverte : une entrée et une sortie, le nombre de véhicules n'est pas constant | 06/12 | choix de Vianney | en vigueur |
| D10 | Arrivées : modèle statistique réaliste (probablement Poisson), à choisir plus tard. Destination de chaque véhicule : modèle statistique, à choisir plus tard | 06/12 | choix de Vianney | arrivées : précisée par D20 ; destination : en vigueur |
| D11 | Test de la vitesse de remontée des bouchons écarté pour l'instant : il ne mesure pas directement la performance de la simulation côté SE. Il reviendra seulement s'il devient nécessaire | 06/12 | choix de Vianney | abandonnée le 11/12 ; le test redevient un critère possible, à discuter avec D5 |
| D12 | Départ : véhicules identiques, un véhicule par cellule, taille de cellule à fixer | 06/12 | choix de Vianney | en vigueur |
| D13 | Pour D8, « libres » s'entend à l'instant `t` (état figé, mise à jour synchrone comme NaSch) : un véhicule ne profite pas de la place que celui de devant libère au même pas | 06/12 | choix de Vianney. Limite à documenter : le temps de réaction est modélisé, mais le flux maximal est plus faible qu'avec une mise à jour séquentielle | en vigueur |
| D14 | Le véhicule a pour état sa position `x` et sa vitesse `v` ; sa longueur `l` (en cellules) est un paramètre ; l'accélération est un paramètre constant du modèle (D6), pas une variable d'état ; la destination est un champ différé, introduit quand elle servira (choix de sortie, de voie) | 11/12 | revue du 11/12 : distinguer état et paramètre ; cohérent avec le code de la tâche 1 | en vigueur |
| D15 | Règles primaires : (1) exclusion : une cellule contient au plus un véhicule à chaque instant (axiome) ; (2) la vitesse est bornée : `0 ≤ v ≤ vmax`. L'absence de collision n'est pas posée : c'est une propriété à démontrer à partir de l'exclusion et de la règle de décélération | 11/12 | revue du 11/12 : ne pas poser comme hypothèse ce qui se démontre | en vigueur |
| D16 | Un véhicule ne saute plusieurs cellules que si toutes sont libres à l'instant `t` (D13). Sur une voie unique sans dépassement, c'est une conséquence de la règle de décélération (à démontrer) ; la règle garde son rôle propre aux zones de conflit (insertions, passages piétons) | 11/12 | revue du 11/12 | en vigueur |
| D17 | Une seule voie tant que les éléments de base ne sont pas terminés ; deux voies ensuite | 11/12 | choix de Vianney ; lève la contradiction entre le cadre (« deux voies par sens ») et `SPEC.md` (« une voie, un sens ») | en vigueur |
| D18 | Écart lu sur la grille d'occupation : nombre de cases libres devant le véhicule, plafonné à `vmax` ; les cases d'indice ≥ `L` comptent comme libres. Le meneur n'est pas une donnée du véhicule mais une relation déduite de la configuration ; aucune liste ordonnée n'est maintenue | 11/12 | choix de Vianney (spec de la tâche 2) : le même mécanisme servira pour plusieurs voies et les zones de conflit | en vigueur |
| D19 | Réserve fixe de `N_MAX = L` véhicules avec un champ `actif` ; un véhicule sorti libère son emplacement ; aucune allocation pendant la simulation ; une entrée sans emplacement libre est refusée (garde-fou, cas impossible tant que l'entrée exige la case 0 libre) | 11/12 | choix de Vianney (spec de la tâche 2) | en vigueur, précisée par D32 |
| D20 | Arrivées : processus de Bernoulli de probabilité `α` par pas (équivalent discret de Poisson) ; file d'attente hors route de capacité `Q_max` ; arrivée perdue et comptée si la file est pleine | 11/12 | choix de Vianney (spec de la tâche 2) ; précise D10 pour les arrivées | en vigueur |
| D21 | Entrée en case 0, si elle est libre après les déplacements, avec `v = min(v_inj, écart)`, l'écart étant lu sur la grille après les déplacements | 11/12 | choix de Vianney (spec de la tâche 2) : sans la borne, un véhicule entré vite derrière un véhicule lent freinerait brutalement au pas suivant | en vigueur |
| D22 | Générateur aléatoire à graine passée en paramètre, tirage uniforme dans [0, 1), écrit dans le projet (splitmix64 ou xorshift), pas `rand()` | 11/12 | choix de Vianney (spec de la tâche 2) : reproductibilité indépendante de la bibliothèque C | remplacée par D27 |
| D27 | Tirage aléatoire sans état : chaque tirage est une fonction pure de (graine, id, t), `tirage(g, id, t) = (mélange(g ^ id·0xD1B54A32D192ED03 ^ t·0x8CB92BA72F3D8DD7) >> 11)·2^−53`, où mélange est le finaliseur de splitmix64 (arithmétique modulo 2^64). id 0 réservé au tirage d'arrivée ; véhicules : id ≥ 1, compteur unique sur toute la simulation ; t = instant du pas en cours. Valeur de contrôle : `tirage(1, 1, 0)` = 0.28224809303269816. Définition exacte : spec de la tâche 2, D22 | 11/12 | choix de Vianney : le résultat ne dépend pas de l'ordre de parcours des véhicules, ce qui permet la comparaison avec la version multiprocessus. Numéro D27 : celui que la spec de la phase 3 réservait à ce tirage ; D23 à D26 restent réservés aux décisions de la phase 3. Finaliseur : splitmix64 (`steele2014`, constantes vérifiées dans `vigna2015splitmix` et `stafford2011`, Mix13). C1, C2 : choisies par Vianney, seule propriété requise : impaires | en vigueur |
| D23 | Un processus par véhicule : à chaque entrée, le parent « simulation » initialise un emplacement de la réserve puis appelle `fork` ; le fils est le véhicule, vit jusqu'à sa sortie et se termine par `_exit` ; le parent récupère sa fin par `waitpid` | 11/12 | choix de Vianney (spec de la phase 3) ; consigne du prof (un processus par véhicule, créé par `fork`) | en vigueur |
| D24 | Mémoire partagée : un seul segment `mmap(MAP_SHARED \| MAP_ANONYMOUS)` créé par le parent avant tout `fork`, contenant paramètres, t, réserve, grille, nouvelles vitesses, compteurs et sémaphores ; `L ≤ L_MAX = 512` | 11/12 | choix de Vianney (spec de la phase 3) | en vigueur |
| D25 | Pas synchrone en deux phases (calcul, déplacement) séparées par une barrière pilotée par le parent avec des sémaphores POSIX non nommés (`pshared = 1`) ; personne n'écrit la grille ni les positions pendant le calcul, personne ne lit la grille pendant le déplacement. Réalise D13 | 11/12 | choix de Vianney (spec de la phase 3) | en vigueur |
| D26 | Propriétaires des écritures : un véhicule n'écrit que son emplacement (x, v, actif) et sa case des nouvelles vitesses ; le parent seul écrit la grille, t, les compteurs, le terminal et les fichiers | 11/12 | choix de Vianney (spec de la phase 3) : écritures disjointes, pas de verrou par case | en vigueur |
| D28 | Référence : pour mêmes paramètres et même graine, `trace.csv` et `compteurs.csv` de la version multiprocessus sont identiques octet par octet à ceux de la version séquentielle (sauf échec de `fork`) | 11/12 | choix de Vianney (spec de la phase 3) | en vigueur |
| D29 | Mode anneau, **mode de mesure seulement** : D1 reste inchangée, la route du modèle est linéaire. Positions modulo L pour l'écart et le déplacement ; un véhicule seul a pour obstacle sa propre case (écart ≤ L − 1). N véhicules fixé, aucune arrivée ni entrée ; placement initial aléatoire (N cases tirées sans remise, k-ième tirage = `tirage(graine, UINT64_MAX, k)`), vitesse 0, ids croissants de l'aval vers l'amont ; T0 pas de mise en régime non écrits dans les fichiers ; passages comptés à la limite x = L → 0. Option `-A`, avec `-N` obligatoire et `-a`, `-i`, `-q` refusés | 11/12, validée le 12/12 | choix de Vianney (réponse E du 11/12) : mesurer la route sans les effets de l'entrée ; détails de codage (R37) validés le 12/12 | en vigueur |
| D30 | Configurations de départ, communes à `./sim` et `./sim_proc` : vide (défaut en route ouverte), pleine, aléatoire (N), bouchon (N véhicules sur les cases 0 à N − 1), toutes à l'arrêt ; ids croissants de l'aval vers l'amont. Option `-c` | 11/12, validée le 12/12 | choix de Vianney (réponses C et E du 11/12) | en vigueur |
| D31 | Panne d'un véhicule : le parent attend `fini` par `sem_timedwait` (tranches de 100 ms) ; à chaque tranche expirée, `waitpid(WNOHANG)` sur chaque véhicule. Panne = fils tué par un signal, ou code ≠ 0, ou fin alors qu'il est actif ; jamais une durée. Arrêt de tous les fils et code 1 | 11/12 | choix de Vianney (réponse B) : `SIGCHLD` n'est pas une panne et expose au réveil perdu | en vigueur |
| D32 | D19 précisée : une entrée sans emplacement libre dans la réserve est un cas impossible (la case 0 libre implique au plus L − 1 véhicules actifs) ; elle est contrôlée par `assert`, pas par un refus | 12/12 | choix de Vianney (R23) ; le journal ne réécrit pas une décision validée | en vigueur |
| D33 | L'affichage est un processus du projet, exécutable C séparé (`visu/visu`), lancé par le parent par `fork` + `exec`, avant les véhicules. `sim` et `sim_proc` ne lient aucune bibliothèque graphique. Raison : le parent fait `fork` à chaque entrée de véhicule ; après un `fork` dans un programme à plusieurs threads, le fils ne peut appeler que des fonctions sûres vis-à-vis des signaux jusqu'à `execve` (`man 2 fork`, DESCRIPTION ; `man 7 signal-safety`). Le parent doit donc rester à un seul thread. Une bibliothèque graphique peut créer des threads (nombre à mesurer en G0) : elle ne doit pas être chargée dans le parent | 12/12 | choix de Vianney (12/12) : C2 avec emprunts à C1 (`Tache_05_interface.md` §1, `docs/analyse_interface.md`) ; version 2 après revue de l'agent | en vigueur |
| D34 | Ressource observable : segment créé par `memfd_create`, distinct du segment de la simulation, marqué `MADV_DONTFORK` (`man 2 madvise`) pour que les véhicules n'en héritent pas la projection. Son descripteur est transmis au consommateur à travers `exec`, puis fermé par le parent. Contenu : topologie, pid du parent, compteur atomique des observations publiées, cause de fin, deux sémaphores `empty` et `full` (`pshared = 1`), tampon circulaire de K_obs observations. Linux seulement, comme `prctl` | 12/12 | choix de Vianney (12/12) : C2 avec emprunts à C1 (`Tache_05_interface.md` §1, `docs/analyse_interface.md`) ; version 2 après revue de l'agent | en vigueur |
| D35 | Observation et marqueur de fin : structures à types de taille fixe, sans remplissage caché, mises à zéro avant d'être remplies, avec nombre magique et version. Topologie écrite une fois. Même format en mémoire et dans les fichiers (`-r`). La fin du flux est un marqueur distinct d'une observation (drapeau `OBS_LAST`, aucun véhicule, cause de fin) ; un fichier sans marqueur est un enregistrement interrompu | 12/12 | choix de Vianney (12/12) : C2 avec emprunts à C1 (`Tache_05_interface.md` §1, `docs/analyse_interface.md`) ; version 2 après revue de l'agent | en vigueur |
| D36 | Le parent est le seul producteur (extension de D26). Il publie l'observation de t après la fin du pas : d'abord dans le fichier `-r`, puis dans le tampon, en attendant une place si besoin. En fonctionnement normal, chaque pas est livré, dans l'ordre. Sur interruption, l'observation qui attend une place est abandonnée pour le direct seulement (le fichier `-r` reste complet). Sur panne d'un véhicule, l'état du pas en cours n'est pas publié. Dans tous les cas où le parent se termine lui-même, il émet le marqueur de fin, qui n'occupe pas de place dans le tampon | 12/12 | choix de Vianney (12/12) : C2 avec emprunts à C1 (`Tache_05_interface.md` §1, `docs/analyse_interface.md`) ; version 2 après revue de l'agent | en vigueur |
| D37 | Commandes de l'affichage : pause, pas à pas et vitesse sont réglés par son rythme de consommation. L'arrêt est un `SIGINT` envoyé au parent, après avoir vérifié que `getppid()` est bien le pid enregistré dans le segment. `sim` et `sim_proc` traitent `SIGINT` de la même façon : le pas en cours se termine, les fichiers sont complets, code 0. Le consommateur ignore `SIGINT` (disposition posée avant `exec`, conservée par `exec` : `man 7 signal`, « Signal dispositions »). Les paramètres du modèle sont fixés au lancement | 12/12 | choix de Vianney (12/12) : C2 avec emprunts à C1 (`Tache_05_interface.md` §1, `docs/analyse_interface.md`) ; version 2 après revue de l'agent | en vigueur |
| D38 | Consommateur absent ou terminé. Échec du lancement (programme introuvable ou non exécutable) : erreur, code 1, avant tout véhicule. Fin du consommateur pendant la simulation : le parent la constate par `waitpid(WNOHANG)` avant chaque publication et pendant l'attente d'une place (tranches de 100 ms), puis cesse de publier, continue sans affichage et finit normalement, CSV et fichier `-r` complets | 12/12 | choix de Vianney (12/12) : C2 avec emprunts à C1 (`Tache_05_interface.md` §1, `docs/analyse_interface.md`) ; version 2 après revue de l'agent | en vigueur |
| D39 | Langages : tout le projet est en C (C11), interface comprise ; C++ seulement si une décision le prévoit. Python sert uniquement à l'analyse des données du rapport (`outils/`), jamais au simulateur ni à l'interface | 12/12 | choix de Vianney (12/12) : C2 avec emprunts à C1 (`Tache_05_interface.md` §1, `docs/analyse_interface.md`) ; version 2 après revue de l'agent | en vigueur |
| D40 | Emplacement : le code de la tâche 5 va dans `phase1_Route_et_Vehicules/` (`visu/`, `tools/`, sources communes dans `src/` et `include/`), sous le même `makefile`. La réorganisation du dépôt en dossiers communs à toutes les phases sera décidée avant le giratoire | 12/12 | choix de Vianney (12/12) : C2 avec emprunts à C1 (`Tache_05_interface.md` §1, `docs/analyse_interface.md`) ; version 2 après revue de l'agent | en vigueur |
| D41 | Bibliothèque graphique : raylib 6.2 (licence zlib), liée statiquement, utilisée seulement dans `visu/`. Sources copiées dans le dépôt, avec la licence. Police : DejaVu Sans, copiée avec sa licence | 12/12 | choix de Vianney (12/12, option (a)). Essai G0 sur la machine de Vianney : 0,53 ms par image avec 1 000 rectangles ; 10 threads après l'ouverture de la fenêtre, 1 avant, ce qui confirme D33 | en vigueur |

## Évolutions envisagées (idée, rien de décidé)
- Route découpée en segments plus fins, véhicules occupant plusieurs cellules : déplacement plus lisse, véhicules de tailles différentes (processus plus ou moins gourmands en ressources).
- La longueur `l` du véhicule est déjà dans la règle de sécurité vue dans la discussion (`d − l`) : la garder comme paramètre, avec `l = 1` au départ.
- D'autres variables pourront changer.

## Idées pour la tâche 2 (08/12) — traitées le 11/12
Traitées par la spec de la tâche 2 (D18 à D22) : meneur et écart par la grille (D18), véhicule sorti inactif (D19), entrée en case 0 (D21), arrivées de Bernoulli (D20). Loi normale des vitesses non retenue (D12 : véhicules identiques).
- Le véhicule de devant est en fin de liste (choix d'implémentation plutôt que de modèle).
- Un véhicule sorti est inactif et n'est plus un obstacle.
- L'écart est la position du meneur moins celle du suiveur moins 1.
- Le premier véhicule n'a pas de meneur.
- Les véhicules partent de la première case.
- Instants d'entrée statistiques (Poisson) ; vitesses statistiques (loi normale envisagée). Remarque de la revue : la vitesse instantanée est un résultat du modèle ; ce qui pourrait être tiré au hasard est la vitesse maximale de chaque véhicule.

## Points à trancher
1. (réglé, voir D13)
2. (réglé, voir D20, D21 ; sortie : D9)
3. Taille de cellule et durée d'un pas (à fixer).
4. Critères de validation à retenir (D5).
5. Destination : à partir de quand elle intervient (choix de sortie au giratoire, choix de voie), pas pour la route simple.

## Points soulevés par la revue du 11/12 (à discuter)
- Mise à jour synchrone et processus : des processus sont asynchrones ; réaliser D13 avec plusieurs processus demandera une barrière à chaque pas et un état à `t` lu par tous. À traiter au passage aux processus.
- Structure de l'état : réglé, grille (D18, D19).
- Générateur aléatoire par véhicule (graine dérivée de l'identifiant), pour que l'ordre d'exécution des processus ne change pas les tirages. Réglé par D27 (tirage fonction de graine, id, t : indépendant de l'ordre d'exécution).
- Mode anneau périodique (densité conservée) pour comparer la simulation aux résultats connus.
- Arrivée quand la première case est occupée : réglé, file d'attente bornée (D20).

## Pour plus tard
- Lien SE : processus par véhicule, zones de conflit comme ressources, équité à l'entrée.
- Piétons.
- Vérifier les chiffres cités dans la discussion (15 à 18 km/h pour la remontée d'un bouchon, 0,2 s de temps intervéhiculaire minimum) dans acproc3 avant de les utiliser.

## Progression
- [x] Définitions de base (D1 à D4)
- [x] Accélération, décélération, saut de cellules (D6 à D8)
- [x] Règle de mise à jour écrite proprement (`SPEC.md` §5, 11/12)
- [x] Entrée et sortie (D20, D21 ; D9)
- [ ] Critères de validation
- [x] Premier code : afficher une route et un véhicule (tâche 1, code terminé le 07/12, validée par Vianney le 11/12)
- [x] Spec de la tâche 2 (plusieurs véhicules, entrée, sortie, aléa) validée le 11/12
- [x] Tâche 2 : plusieurs véhicules, aléa, entrée, sortie, fichiers (validée le 11/12)
- [x] Phase 3 : un processus par véhicule (code terminé le 11/12, D23 à D26, D28)

## Séances
- 11/12 : passage d'opencode à Claude Code. Revue des décisions D1 à D13 : D2, D3, D8 reformulées (D14, D15, D16), D11 abandonnée, D17 ajoutée, D5 reste ouverte. Idées de la tâche 2 consignées comme pistes. Ajout de `docs/`, `rapport/`, `outils/` et de la configuration `.claude/`. Tâche 1 validée. Spec de la tâche 2 validée (`phase1_Route_et_Vehicules/Tache_02_plusieurs_vehicules.md`), décisions D18 à D22. Commits : par Vianney ou par Claude sur son ordre (`CLAUDE.md`). `RISQUES.md` créé. D22 remplacée par D27 (tirage sans état).
- 11/12 (suite) : tâche 2 terminée et validée (sous-tâches 2.1 à 2.6). D22 remplacée par D27 (tirage sans état). V4 : compteur des véhicules posés à la main (option 1). Option `-o` ajoutée pour l'emplacement des CSV. Observation : saturation de l'entrée pour `v_inj = 0` (`RISQUES.md`, R36).
- 11/12 (suite) : phase 3 réalisée (`sim_proc`, un processus par véhicule), identique à `sim` (V11, V13) ; V12, V14, échecs de fork et mort du parent vérifiés. D23 à D26 et D28 consignés. R1, R2 traités ; R3 en option (a) ; R18 traité par `prctl(PR_SET_PDEATHSIG)`.
- 12/12 : revue du code (`REVUE_CODE_2026-12-12.md`), aucun défaut trouvé dans le code C du modèle ni du protocole. Décisions D29 à D32 consignées. Capacité de l'entrée : modèle inchangé, question reportée au giratoire (revue, §4 ; `RISQUES.md`, R39). Corrections de l'estimateur du débit de sortie d'un bouchon (T3) et du faux échec des tests de processus (T4). Création de `BUGS.md`.
- 12/12 (suite) : décisions D33 à D40 ; tâche 5 ouverte ; G0 confiée à Vianney ; étapes 1 à 5 confiées à l'agent ; `make check` en trois modes ; Ctrl-C de `sim`.
