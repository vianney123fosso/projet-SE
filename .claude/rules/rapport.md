---
paths:
  - "rapport/**"
---

# Règles pour le rapport (LaTeX)

- Chaque chapitre commence par un bloc de commentaires : statut (`squelette`,
  `brouillon-claude`, `brouillon-vianney`, `relu`, `validé`), objectif, hypothèses et
  décisions utilisées. Le tenir à jour.
- Ne rédiger un passage que sur demande. Un texte de Claude reste `brouillon-claude`
  jusqu'à relecture par Vianney. Ne jamais passer un chapitre en `validé`.
- Environnements de `preambule.tex` : `definition`, `hypothese`, `regle`,
  `proposition`, `preuve`, `remarque`. Une hypothèse porte son identifiant `H-xx` ;
  une proposition a une preuve ou porte le mot « conjecture ».
- `\cite{cle}` : la clé existe dans `references.bib` et `docs/sources.md`.
- Unités avec `siunitx`.
- Figures produites uniquement par un script de `outils/`, légende avec le script et
  les paramètres (graine, p, vmax, L, nombre de pas).
- Avant de dire qu'une modification est faite : `make -C rapport` sans erreur, et
  signaler les références non définies. Si `latexmk` est absent en local, indiquer le repli Overleaf (R33).
