---
name: fin-session
description: Clôture d'une séance. Met à jour l'état et prépare l'entrée de journal et le commit, pour pouvoir reprendre à tout moment.
disable-model-invocation: true
---

Clôture de séance.

1. Vérifie la régression complète dans les trois modes (`.claude/rules/code.md`) :
   - `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check`
   - `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check MODE=verifs`
   - `make -C phase1_Route_et_Vehicules clean && make -C phase1_Route_et_Vehicules check MODE=debug`
   Et, si le rapport a changé, `make -C rapport`. Note ce qui passe et ce qui échoue, sans rien masquer.
2. Mets à jour `ETAT.md` (fait, en cours avec ce qui manque, prochaine action précise,
   discussions ouvertes, date) et `BUGS.md` (défauts trouvés ou corrigés).
3. Propose la ligne à ajouter dans la section « Séances » de `journal.md` (fait, décidé,
   reste). L'ajouter seulement après accord.
4. Vérifie la cohérence : chaque `Dxx`, `H-xx`, clé de citation et critère mentionné
   dans le code, `SPEC.md` ou le rapport existe dans son registre. Liste les écarts.
5. Montre `git status` et propose un ou plusieurs commits au format de
   `docs/methode.md`, avec la liste exacte des fichiers. Vianney commite, ou Claude sur son ordre explicite.
