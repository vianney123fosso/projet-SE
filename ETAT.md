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
Spec de la phase 3 (`phase1_Route_et_Vehicules/SPEC_phase3.md`) : proposée, relue, non validée.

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

1. Relecture par Vianney de `SPEC.md` §5 et de H-01 à H-03.
2. Ligne de la phase 3 dans `SPEC.md` §10 (texte proposé, accord attendu).
3. Trancher R19 (définition de V13), R9–R11 (renvois et nommage dans la spec de la phase 3).
4. Suivre `RISQUES.md` : y revenir quand la tâche concernée arrive.

## Discussions ouvertes

- D5 : critères de validation (`docs/validation.md`).
- Points à trancher 3 à 5 du journal ; points restants de la revue du 11/12.
- Plan du rapport (`rapport/chapitres/`) : à valider.
- `references.bib` : l'entrée `barlovic1998` porte l'eprint cond-mat/9810306 (celui de
  `evans1999`) alors que `sources.md` donne cond-mat/9804170. À vérifier.

## Informations manquantes

Voir `docs/consignes.md`, zones `À COMPLÉTER`.
