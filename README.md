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
├── docs/
│   ├── consignes.md          consignes du prof
│   ├── methode.md            cycle de travail, commits, reprise
│   ├── hypotheses.md         hypothèses H-xx
│   ├── notations.md          symboles, unités, nature des grandeurs
│   ├── correspondance-se.md  trafic ↔ systèmes d'exploitation
│   ├── validation.md         critères de validation (D5)
│   ├── format_observation.md format des observations (-r, D35)
│   ├── sources.md            références et statut de vérification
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
make -C rapport                            # rapport/build/main.pdf
```

Prérequis : `gcc`, `make` ; LaTeX avec `latexmk`, `babel-french`, `siunitx`,
`todonotes`, `cleveref`, `algorithmicx` ; Python 3 avec numpy et matplotlib.

## Avec Claude Code

| Commande | Usage |
|----------|-------|
| `/reprise` | début de séance : point sur l'état, tâche proposée |
| `/decision <question>` | instruire une décision ; Vianney tranche |
| `/relecture <fichier>` | audit de rigueur par un relecteur indépendant |
| `/fin-session` | mise à jour de `ETAT.md`, entrée de journal, message de commit |
