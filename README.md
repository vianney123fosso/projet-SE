# Projet SE — simulation d'un giratoire

ENSPY, génie informatique, niveau 3. Auteur : Vianney.

Simulation du trafic routier et piétonnier sur un giratoire, où chaque véhicule et
chaque flux de piétons est un processus. Le livrable principal est le rapport : il
construit les modèles mathématiques, démontre leurs propriétés, ramène la situation à
un problème de systèmes d'exploitation et propose une solution.

## Par où commencer

1. `ETAT.md` : où en est le projet, prochaine action.
2. `journal.md` : décisions et points ouverts.
3. `SPEC.md` : ce que le code doit faire.
4. `docs/methode.md` : comment on travaille, format des commits.

## Arborescence

```
.
├── CLAUDE.md                 règles pour Claude Code (chargé à chaque session)
├── ETAT.md                   état courant, fichier de reprise
├── journal.md                registre des décisions, idées, points à trancher
├── SPEC.md                   spécification du code (décisions validées uniquement)
├── BUGS.md                   défauts à corriger (B1, B2…)
├── RISQUES.md                registre des risques et points ouverts (R1, R2…)
├── docs/
│   ├── consignes.md          consignes du prof
│   ├── methode.md            cycle de travail, commits, reprise
│   ├── hypotheses.md         hypothèses H-xx
│   ├── notations.md          symboles, unités, nature des grandeurs
│   ├── correspondance-se.md  trafic ↔ systèmes d'exploitation
│   ├── validation.md         critères de validation (D5)
│   ├── format_observation.md format des observations (-r, D35)
│   ├── analyse_interface.md  comparaison des architectures d'affichage (12/12)
│   ├── brief_interface.md    brief initial de l'interface graphique (12/12)
│   ├── sources.md            références et statut de vérification
│   ├── archives/             fichiers de travail terminés (consignes, revues, réponses)
│   └── lectures/             notes de lecture
├── phase1_Route_et_Vehicules/  code de la phase 1 (C11)
├── rapport/                  rapport LaTeX
├── outils/                   scripts Python des figures
├── donnees/                  sorties de simulation (non versionnées)
└── .claude/                  configuration Claude Code (règles, commandes, relecteur)
```

## Commandes

```
make -C phase1_Route_et_Vehicules          # compile ./sim
make -C phase1_Route_et_Vehicules run      # compile et lance
make -C phase1_Route_et_Vehicules check    # régression complète ; MODE=verifs ou MODE=debug
make -C phase1_Route_et_Vehicules debug    # ASan/UBSan, exécutables dans build/debug/
make -C phase1_Route_et_Vehicules visu     # fenêtre d'affichage (visu/visu)
make -C rapport                            # rapport/build/main.pdf
```

Prérequis : `gcc`, `make` ; LaTeX avec `latexmk`, `babel-french`, `siunitx`,
`todonotes`, `cleveref`, `algorithmicx` (non installé localement, voir `RISQUES.md`, R33) ;
Python 3 avec numpy et matplotlib (environnement `.venv` à configurer, voir `BUGS.md`, B1).

## Affichage

`visu` montre une simulation dans une fenêtre, en direct (`-g`) ou relue depuis un fichier
(`-r`). La simulation, les tests et `make check` n'en dépendent pas (D33).

Installation, pour l'affichage seulement : raylib 6.2 et la police sont dans le dépôt
(`visu/raylib/`, `visu/police/`, D41) ; il faut en plus les en-têtes de X11 et d'OpenGL :

```
sudo apt install libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl-dev
```

Depuis `phase1_Route_et_Vehicules/` :

```
make && make visu
./sim_proc -L 60 -a 0.6 -p 0.3 -T 500 -g ./visu/visu              # en direct
./sim_proc -L 60 -a 0.6 -p 0.3 -T 500 -r ../donnees/route.obs     # enregistrer
./visu/visu ../donnees/route.obs                                  # relire
```

En relecture, la fenêtre s'ouvre en pause, à t = 0 ; en direct, elle s'ouvre en lecture.

| Touche | Effet |
|--------|-------|
| Espace | lecture ou pause ; à la fin, reprend au début |
| → et ← | un pas en avant, en arrière |
| + et − | vitesse de lecture : 1, 2, 5, 10, 20, 60 pas/s |
| Début, Fin | première, dernière observation |
| F12 | capture dans un sous-dossier `captures/` : à côté du fichier `.obs` en relecture, dans le dossier `-o` en direct |
| Échap | quitter |

En direct, l'affichage règle le rythme : en pause il ne lit plus rien, le tampon de 64
observations se remplit et la simulation attend (D37). Le panneau de droite donne l'état de la
simulation et le remplissage du tampon. Le bouton « Arrêter la simulation » équivaut à un
Ctrl-C. Les 1 000 dernières observations lues sont gardées pour revenir en arrière. À la fin,
la simulation attend que la fenêtre soit fermée ; un Ctrl-C dans le terminal la ferme aussi.
Fenêtre fermée en cours de route : la simulation continue seule.

`tests/scenarios_visu.sh` fait passer les cinq scénarios de fin un par un et compte les
processus restants.

Codes de retour de `visu` : 0 à la fermeture de la fenêtre ; 1 si le fichier est invalide ou si la
fenêtre ne peut pas s'ouvrir ; 2 si le fichier est coupé avant toute donnée.

## Avec Claude Code

| Commande | Usage |
|----------|-------|
| `/reprise` | début de séance : point sur l'état, tâche proposée |
| `/decision <question>` | instruire une décision ; Vianney tranche |
| `/relecture <fichier>` | audit de rigueur par un relecteur indépendant |
| `/fin-session` | mise à jour de `ETAT.md`, entrée de journal, message de commit |
