# État du projet

Fichier de reprise. Toute session (Vianney seul ou Claude Code) commence ici.
À mettre à jour à la fin de chaque tâche.

Dernière mise à jour : 2026-12-11

## Où on en est

Phase 1 : route droite, une voie, un sens (D17).
Tâche 1 validée le 11/12.
Tâche 2 (plusieurs véhicules, décélération, aléa, entrée, sortie) : spec validée le 11/12
(`phase1_Route_et_Vehicules/Tache_02_plusieurs_vehicules.md`), décisions D18 à D22.
Règle de mise à jour écrite dans `SPEC.md` §5, avec la preuve de l'exclusion et le
corollaire D16 (à relire par Vianney).
Sous-tâches 2.1, 2.2, 2.3 : code terminé le 11/12. V5 complet (t = 0, 1, 2 conformes), V6
identique à la tâche 1 (sortie à t = 12) ; builds normal, `-DVERIFS` et ASan/UBSan : sorties
identiques, aucune assertion. Validation de Vianney attendue.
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
Réponses de Vianney A à G (`DECISIONS_A_PRENDRE.md`, `reponses.md`) réalisées le 11/12, non
commitées : panne d'un véhicule détectée (B, `tests/mort_vehicule.sh`) ; configurations de
départ `-c vide|pleine|aleatoire|bouchon`, `-N` (C) ; V13 « route pleine » identique entre
`sim` et `sim_proc` ; mode anneau `-A`, mise en régime `-w`, colonne `passages` (E b) ;
`tests/test_anneau.c` ; `outils/mesures_anneau.py` (provisoire) ; sources du tirage vérifiées
(G). Régression complète OK en build normal, `-DVERIFS`, ASan/UBSan + `-DVERIFS`. Route
ouverte inchangée par rapport à `1acfaa1`.

## Fait

- Tâche 1 (code et validation).
- Décisions D1 à D22 et D27 (D22 remplacée par D27 ; statuts dans `journal.md`).
- Spec de la tâche 2 ; `SPEC.md` §5, §6, §10 réécrits ; notations, sources (ajout
  `cheybani2000b`), hypothèses H-01 à H-03 (proposées).
- Règle des commits : par Vianney, ou par Claude sur son ordre (`CLAUDE.md`).
- `RISQUES.md` : registre des risques et points ouverts (R1–R35).

## En cours

Rien.

## Prochaine action

1. Vianney : relire les changements du 11/12 (réponses A à G), valider D29 à D31 (texte
   proposé à la fin de `DECISIONS_A_PRENDRE.md`) et les choix de R37 ; décider des commits.
2. R39 : la capacité de l'entrée n'est pas égale au débit de sortie d'un bouchon à p = 0
   (0,50 contre 0,84) ni à p = 0,3 (0,41 contre 0,47). À trancher avant D5 (critère C-f).
3. D5 : dans la conversation du rapport, à partir de `docs/validation.md` et des mesures
   sur l'anneau (`donnees/anneau/`).
4. Relecture par Vianney de `SPEC.md` §5 et de H-01 à H-04.
5. R38 : reporter les ajouts de sortie (en-tête, colonne `passages`) dans la spec de la tâche 2.

## Discussions ouvertes

- D5 : critères de validation (`docs/validation.md`).
- Points à trancher 3 à 5 du journal ; points restants de la revue du 11/12.
- Plan du rapport (`rapport/chapitres/`) : à valider.
- `matplotlib` ne se charge pas (conflit avec NumPy 2) : aucune figure possible tant que
  l'environnement Python n'est pas réparé (environnement virtuel avec `outils/requirements.txt`).
- `references.bib` : l'entrée `barlovic1998` porte l'eprint cond-mat/9810306 (celui de
  `evans1999`) alors que `sources.md` donne cond-mat/9804170. À vérifier.

## Informations manquantes

Voir `docs/consignes.md`, zones `À COMPLÉTER`.
