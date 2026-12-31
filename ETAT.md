# État du projet

Fichier de reprise. Toute session (Vianney seul ou Claude Code) commence ici.
À mettre à jour à la fin de chaque tâche.

Dernière mise à jour : 2026-12-31 (tâche 11)

## Où on en est

Phase 1 : route droite, une voie, un sens (D17).
Tâche 1 validée le 11/12.
Tâche 2 (plusieurs véhicules, décélération, aléa, entrée, sortie) : spec validée le 11/12
(`phase1_Route_et_Vehicules/Tache_02_plusieurs_vehicules.md`), décisions D18 à D22.
Règle de mise à jour écrite dans `SPEC.md` §5, avec la preuve de l'exclusion et le
corollaire D16 (à relire par Vianney).
Sous-tâches 2.1, 2.2, 2.3 : code terminé le 11/12. V5 complet (t = 0, 1, 2 conformes), V6
identique à la tâche 1 (sortie à t = 12) ; builds normal, `-DVERIFS` et ASan/UBSan : sorties
identiques, aucune assertion.
Sous-tâche 2.4 : code terminé le 11/12. Tirage D27 (`src/alea.c`, valeur de contrôle vérifiée),
facteur aléatoire, graine `uint64_t`, L ≤ 512. V5, V6, V7 et le tirage dans `tests/` (`make test`),
tous OK en build normal, `-DVERIFS` et ASan/UBSan. Sous-tâches 2.1 à 2.4 validées et commitées
(`b52d4ed`, `8b2c5af`).
Sous-tâche 2.5 : code terminé le 11/12. Arrivées (tirage d'id 0), file bornée, entrée (D20, D21),
V4 avec compteur `placed` (R20, option 1). Tests V8, V9, V10 ajoutés. Validée le 11/12.
Sous-tâche 2.6 : code terminé le 11/12. Ligne de commande (`getopt`, contrôles, code 1), option
`-o` ajoutée (R27), `trace.csv` et `compteurs.csv` (en-tête avec paramètres et graine, tri par id),
`balayage_alpha.sh`. Fichiers comparés à l'affichage sur 3 000 pas : aucune incohérence ; V7 par
`diff` des CSV. 7 tests OK en build normal, `-DVERIFS` et ASan/UBSan.
Tâche 2 validée le 11/12.
Phase 3 (un processus par véhicule) : code terminé et commité le 11/12. `sim_proc`, `src/proc.c`,
`compare_phases.sh`, tests V11 à V14, échecs de fork, mort du parent (`prctl`, R18) : tous OK en
build normal, `-DVERIFS` et ASan/UBSan. D23 à D26 et D28 consignés.
Spec de la tâche 3 (processus) validée, renommée `Tache_03_processus.md` (tâche 4 = critères
de validation, `SPEC.md` §10).
Réponses de Vianney A à G (`docs/archives/DECISIONS_A_PRENDRE.md`, `docs/archives/reponses.md`) réalisées le 11/12 : panne d'un véhicule détectée (B, `tests/mort_vehicule.sh`) ; configurations de
départ `-c vide|pleine|aleatoire|bouchon`, `-N` (C) ; V13 « route pleine » identique entre
`sim` et `sim_proc` ; mode anneau `-A`, mise en régime `-w`, colonne `passages` (E b) ;
`tests/test_anneau.c` ; `outils/mesures_anneau.py` (provisoire) ; sources du tirage vérifiées
(G). Régression complète OK en build normal, `-DVERIFS`, ASan/UBSan + `-DVERIFS`. Route
ouverte inchangée par rapport à `1acfaa1`.
Revue du code le 12/12 (`docs/archives/REVUE_CODE_2026-12-12.md`) : aucun défaut trouvé dans le code C du
modèle ni du protocole. T1 à T5 réalisées : D29 à D32 dans `journal.md` ; débit de sortie d'un
bouchon par moindres carrés (R40) ; comptage des processus corrigé dans trois tests ; `BUGS.md`
créé. Régression OK en build normal, `-DVERIFS` et ASan/UBSan + `-DVERIFS`.

## Fait

- Tâche 1 (code et validation).
- Décisions D1 à D41 (statuts dans `journal.md`).
- Spec de la tâche 2 ; `SPEC.md` §5, §6, §10 réécrits ; notations, sources (ajout
  `cheybani2000b`), hypothèses H-01 à H-03 (proposées).
- Règle des commits : par Vianney, ou par Claude sur son ordre (`CLAUDE.md`).
- `RISQUES.md` : registre des risques et points ouverts (R1–R44).
- `BUGS.md` : défauts à corriger (B1–B21).
- Tâche 5, interface graphique : terminée le 12/12, contrôle visuel fait et G3, G4 validées par
Vianney le 13/12 (spec version 2 validée le 12/12, `Tache_05_interface.md` ; étapes
dans `docs/archives/CONSIGNES_TACHE5_2026-12-12.md` ; P1 et P2 : option (a)). Bilan par étape :

- **Étape 0** : T1 à T5 de la revue commitées (sept commits, `ffa0cc5` à `08f5437`).
- **Étape 1** : `makefile` en trois modes (`MODE=normal|verifs|debug`, un dossier d'objets et
  d'exécutables par mode), cible `make check`, V13 dans `compare_phases.sh`, Ctrl-C de `sim`
  (D37, `src/interrupt.c`, `tests/interruption_sim.sh`). Les trois commandes de régression
  passent. B2, B12, B13 corrigés ; B14 ajouté.
- **Étape 2** : D33 à D40 dans `journal.md` ; textes reportés dans `SPEC.md`, `CLAUDE.md`,
  `code.md`, `docs/`, `RISQUES.md` (R41 à R44), `.gitignore` ; spec déplacée dans la phase 1,
  brief et analyse dans `docs/` ; B1 passe en P2. Aucun code.
- **Étape 3 (G1)** : `-r fichier.obs` dans `sim` et `sim_proc`, lecteur `obs_dump`, format décrit
  dans `docs/format_observation.md`. `compare_phases.sh` relance chaque cas avec `-r` : CSV
  inchangés, observations identiques entre les deux versions. Tests `test_observ.c` et
  `interruption_obs.sh`. Les trois commandes de régression passent.
- **Étape 4 (G2)** : `-g programme` lance un consommateur relié par un tampon partagé de 64
  observations (`src/obsbus.c`) ; `obs_dump` sert de consommateur de test ; `proc_destroy` et
  `proc_abort` découpés. Dix scénarios dans `tests/ressource_observable.sh`, aussi avec un tampon
  d'une seule place (build `k1`) ; sept défauts introduits exprès, tous détectés. Les trois
  commandes de régression passent.
- **Étape 5** : bilan. Non lancés : `tests/echecs_fork.sh` (manuel, R28), `outils/mesures_anneau.py`.
  Points de la spec à connaître :
  - dossier du build `k1` : la spec dit `build/k1/`, les consignes `build/k1-$(MODE)/` ; réalisé
    `build/k1/$(MODE)/` ;
  - au-delà de la spec : les CSV sont fermés avant d'attendre l'affichage ; le `SIGTERM` du second
    Ctrl-C part du gestionnaire de signal ; `obs_dump` refuse aussi un véhicule hors de la
    topologie, un drapeau inconnu et un marqueur mal formé ; un consommateur compilé avec un autre
    `OBS_SLOTS` est refusé.
- **G0** : essai dans `essais/` (ignoré par git), D41 : raylib 6.2 et police DejaVu Sans dans le
  dépôt, liées statiquement.
- **Étape 6 (G3)** : `make visu`, `visu fichier.obs` : lecture, pas à pas, vitesses, capture F12.
  `source.c`, `timeline.c` et `layout.c` testés sans fenêtre (`tests/test_visu.c`) ; seuls
  `main.c` et `draw.c` incluent raylib. Fenêtre essayée dans les trois modes, avec des touches
  simulées ; positions comparées à `obs_dump` sur la route (t = 130) et l'anneau (t = 3). Deux
  réglages dus à raylib : sa capture automatique par F12 est coupée à la compilation ; en debug,
  la fuite de 408 octets de GLFW et X11 est exclue du rapport (une fenêtre raylib vide la donne).
- **Étape 7 (G4)** : `-g ./visu/visu`. Source « tampon » dans `source.c`, testée sans fenêtre par
  `tests/lecteur_visu.c` et `tests/source_directe.sh` (dans `make check`) ; panneau d'état, bouton
  d'arrêt, historique de M_obs = 1 000 observations (8,3 Mo, valeur gardée). Cinq scénarios et la
  panne d'un véhicule joués dans la fenêtre avec touches, clic et Ctrl-C simulés : codes attendus,
  aucun processus restant. Six défauts introduits dans des copies, tous détectés.
  Points non fixés par la spec : en direct, la fenêtre s'ouvre en lecture ; la fin de la
  simulation apparaît dans le panneau dès qu'elle a lieu, même s'il reste des observations à voir.
- **Revue du 13/12** (sur `3a7526e`) : interface conforme. Six points corrigés, un commit et une
  régression complète par point (B16 à B21) : fichiers de sortie non transmis au consommateur,
  raylib recompilée quand ses options changent, fin de l'affichage par `waitid`, captures de la
  relecture à côté du `.obs`, message de capture effacé quand t change, fichiers de travail de la
  racine dans `docs/archives/`.

## En cours

Tâche 12, jalon 2 (branche `tache-12`, non commitée), à valider par Vianney dans la fenêtre :
simulation branchée sur `visu` (interpolation, piétons, états, calque SE, courbes, commandes),
`CMD_RESET`, préréglages 1 à 3. `make check` OK dans les trois modes, `check-tache11` OK en normal,
`make visu` OK. Chemin en direct joué en fenêtre cachée avec des clics scénarisés ; clavier et
souris réels non essayés.
Écarts à la maquette : voitures réduites (26 à 32 unités au lieu de 46, pour tenir 40 par voie),
route repliée en rangées de 30 cases, un seul compteur de famine par file, pas de bus.
Recouvrements : aucun sur un pas ; un instant intermédiaire sur 1000 pas dans trois scénarios sur
quatre (`tests/test_visu.c`).
Reste : supprimer `visu/assets/Overpass-Regular/` (`rm -rf` interdit à Claude) ; ajouter
`visu/assets/overpass/` au dépôt. À proposer : décision `CMD_RESET` au journal, `SPEC.md`.
Le préréglage « Fluide » finit par montrer de la famine aux entrées (règles R24 et piétons, B23).

Tâche 11 (branche `tache-11`, non commitée) : `--garantie` et `--tolerante` exclusifs ;
`wait_steps` et états `FLUID`/`SLOW`/`FAMINE`/`DEADLOCK` (observations version 5,
`obs_dump --etats`) ; `scripts/campagne_mesures.sh`, `tools/campagne.c`, `make campagne`.
`make check` OK dans les trois modes, `make check-tache11` OK en normal, `make visu` OK.
Lancée avec 5 graines seulement ; la campagne à 30 graines reste à lancer.
Provisoire : L = 100 (S1), grilles de α, p, β, (ε, H). `DEADLOCK` : voie pleine et à l'arrêt à
l'instant observé. S3 et S4 sans `--priorite-anneau` sauf la configuration qui la nomme.
`SPEC.md` et journal à compléter pour l'exclusion (texte à proposer).

Tâche 10 (non commitée) : piétons (8 flux, `src/modele/pietons.c`), `--garantie`, `--tolerante`,
`--antifamine`, `--regle-c3`, `-b`, observations version 4, passages et badges dans `visu/`,
`make check-tache10`, `make demo-soutenance`. `make check` OK dans les trois modes,
`check-tache10` OK en normal, `make visu` OK ; rendu vérifié sur images (fenêtre cachée), ni la
fenêtre interactive ni `demo-soutenance` essayées. `docs/journal_rapport.md` absent du dépôt.
Mesuré (β = 0,15, α = 0,6, 20 000 pas) : témoin bloqué (moins de 100 sorties), G1 + G2 environ
19 500 sorties.
Interprétations provisoires à valider par Vianney :
- un flux par sens et par branche (S→E, E→S) ; τ_p = 3 pas par moitié ; une vague prend toute la
  file ; des flux opposés partagent une moitié ;
- G1 : une vague S→E n'entre que si E est libre et réserve les deux moitiés ; sans G1, la seconde
  moitié n'est réservée qu'au bout de la première ;
- G2 : K ≤ N − 1 sur chaque voie (dernière admission refusée, plus grand id) ;
- tolérante : risque = 1 si le véhicule sur E est bloqué, p^H s'il peut avancer ; ε = 0,01 non
  fixé par R77 ; après H pas bloquée, la vague revient au trottoir (ajout de la fiche) ;
- M_p : après M_p piétons, pause de τ_p pas ; M_e : jeton après M_e pas à la ligne, qui retient
  l'anneau et lève la fenêtre ; ℓ_max : cellule extérieure voisine retenue ; les deux retenues
  sont suspendues si la voie n'a plus deux places ;
- C3 appliquée aux deux moitiés ; `--tolerante 1` l'emporte sur le G1 strict de `--garantie`.

Tâche 9 (non commitée) : `-T 0`, commandes en direct (`--cmd-fd`, `src/obs/cmdbus.c`), observations
version 3, tableau de bord (D) et graphes (H) dans `visu/`, `make check-tache9`, `make demo-live`,
`make demo-route2-amb`. `make check` OK dans les trois modes. À valider par Vianney : en `-T 0` le
parent n'a que 2 observations d'avance ; fermer la fenêtre arrête alors la simulation ; `-T 0`
signifiait auparavant « aucun pas » ; CSV réduits à la ligne finale avec `-g` sauf `--trace`.
Blocage du giratoire témoin : B22 (R69).

Tâche 8 (non commitée) : giratoire à deux voies (`--giratoire`, `src/modele/{topo_giratoire,giratoire}.c`),
interrupteurs `--priorite-anneau`, `--sortie`, `--rabattement`, `--temoin`, `make check-tache8`,
`make demo-tache8`, couleurs de l'ambulance et repères de voie dans `visu/`. `make check` et
`make check-tache8` OK dans les trois modes ; rendu vérifié sur images, fenêtre interactive non essayée.
Choix provisoires à valider par Vianney :
- `--rabattement 0` : rabattement manqué, le véhicule attend sur la voie intérieure devant sa sortie
  (1 : tour de plus) ; dernier tronçon = les s dernières cellules avant la sortie ;
- témoin = `0`, `attente`, `0`, et c'est le défaut ;
- chaque cellule du trajet d'un pas est réservée (pas seulement la cellule d'arrivée) ;
  entre deux entrants ou deux véhicules de l'anneau : position, puis plus petit id ;
- entrée en voie intérieure : traversée de la cellule extérieure en diagonale, un seul pas ;
- sorties dans la file 0 de la branche ; la file sortante 1 reste vide ;
- `-a` par branche (défaut 0.3), `-q` par file (au plus 64).
Constat : sur la route `-k 2`, la voie 1 (gauche) est dessinée sous la voie 0 dans le sens de marche.

Tâche 7 (branche `tache-07`, non commitée) : route à deux voies (`-k 2`), ambulance (`-G`, `-I`,
`-P`), cession, retour, arbitrage `src/se/conflit.c`, `make check-tache7`,
`make mesure-ambulance` (résultats dans `donnees/mesure_ambulance.csv`, L et α provisoires).
À valider par Vianney : changement de voie seulement si la case voisine est libre ; un véhicule de
l'autre voie peut dépasser dans le même pas la case d'arrivée d'un changement (exclusion
respectée) ; « dépassé » = ambulance strictement devant ; p = 0,2 et γ = 0,02 par défaut en
`-k 2` seulement. `docs/journal_rapport.md`, cité par la fiche, n'existe pas.

Tâche 6 (branche `tache-06`, non commitée) : code à la racine, graphe de cellules,
`OBS_VERSION = 2`. `make check` dans les trois modes, CSV identiques à la phase 1, `make visu`.
Restent : supprimer `phase1_Route_et_Vehicules/` (résidus de build et ancien `makefile`) ;
§3.5 de la fiche hors découpage (palette, `Camera2D`, `theme.h`), non fait ; fenêtre non
essayée à l'écran.

## Prochaine action

1. D5 (tâche 4) : dans la conversation du rapport, à partir de `docs/validation.md` et des mesures sur
   l'anneau (`donnees/anneau/`).
2. Relecture par Vianney de `SPEC.md` §5 et de H-01 à H-04.
3. Textes à proposer à Vianney : `SPEC.md` pour D29 à D31 (B3), journal (B4), arbitrage B10 (`-N` en anneau).

La capacité de l'entrée (R39) est reportée au giratoire : ne pas modifier D20 ni D21.

## Discussions ouvertes

- D5 : critères de validation (`docs/validation.md`).
- Points à trancher 3 à 5 du journal ; points restants de la revue du 11/12.
- Plan du rapport (`rapport/chapitres/`) : à valider.

## Informations manquantes

Voir `docs/consignes.md`, zones `À COMPLÉTER`.
