# Registre des hypothèses

Une hypothèse est posée, pas démontrée. Tout ce qui se démontre à partir d'elles est une
proposition et va dans le rapport (chapitre 3 ou annexe A), pas ici.

Statuts : `proposée`, `validée`, `relâchée` (remplacée par une hypothèse plus générale).

Origine : `observation` (fait physique), `source` (littérature), `simplification`
(choix assumé pour rendre le modèle traitable).

## Modèle d'entrée

```
### H-xx — Titre
- Énoncé (mathématique) :
- Origine : observation | source | simplification
- Justification :
- Source :
- Traduction SE :
- Relâchée à l'étape :
- Testée par : (critère dans validation.md)
- Statut :
- Décision liée (journal.md) :
```

---

Aucune hypothèse validée pour l'instant. Les hypothèses seront écrites à l'étape 1
à partir des décisions en vigueur de `journal.md` (D1, D4, D6, D7, D9, D12 à D16).

## Hypothèses issues de la tâche 2 (proposées le 11/12, à valider)

### H-01 — Arrivées de Bernoulli
- Énoncé (mathématique) : les variables `A_t ∈ {0, 1}` (arrivée au pas `t`) sont indépendantes, de même loi, avec `P(A_t = 1) = α`.
- Origine : simplification
- Justification : équivalent discret d'un processus de Poisson (temps entre arrivées géométriques) ; une seule case d'entrée, donc au plus une entrée par pas.
- Source : aucune pour l'instant (résultat classique de probabilités, référence à trouver si le rapport l'utilise).
- Traduction SE : producteur de la file d'entrée (producteur/consommateur).
- Relâchée à l'étape : à préciser (plusieurs arrivées par pas si `Δt` grand).
- Testée par : V9 de la tâche 2 (arrivées / T proche de α).
- Statut : proposée
- Décision liée (journal.md) : D20

### H-02 — Aval libre
- Énoncé (mathématique) : pour l'écart, toute case d'indice `≥ L` est libre.
- Origine : simplification
- Justification : la route est ouverte (D9) ; rien en aval ne freine le véhicule de tête.
- Source : —
- Traduction SE : aucune ressource à acquérir pour sortir.
- Relâchée à l'étape : raccordement au giratoire (la sortie devient une zone de conflit).
- Testée par : —
- Statut : proposée
- Décision liée (journal.md) : D18, D9

### H-03 — Ralentissement aléatoire indépendant
- Énoncé (mathématique) : les tirages `ξ_i(t)` sont indépendants entre véhicules et entre pas, uniformes dans [0, 1) ; la probabilité `p` est la même pour tous.
- Origine : source (étape aléatoire de NaSch)
- Justification : D4 étape 3, D12 (véhicules identiques).
- Source : `nagel1992`, endroit précis à noter après lecture.
- Traduction SE : tirage fonction de (graine, id, t) (D27) : chaque processus calcule ses tirages sans état partagé.
- Relâchée à l'étape : —
- Testée par : V7 de la tâche 2 (reproductibilité, pas l'indépendance).
- Statut : proposée
- Décision liée (journal.md) : D4, D27

## Hypothèse issue du mode anneau (proposée, à valider)

### H-04 — Bord périodique (mode anneau)
- Énoncé (mathématique) : en mode anneau, les cases se lisent modulo `L` : la case `L` est la case 0, pour l'écart comme pour le déplacement ; le nombre de véhicules `N` est constant.
- Origine : simplification (dispositif de mesure, pas une route réelle)
- Justification : supprime les effets de l'entrée et de la sortie (R36) ; la densité `ρ = N/L` est fixée, ce qui permet de mesurer le débit en fonction de la densité.
- Source : aucune pour l'instant (dispositif courant dans la littérature NaSch, endroit précis à trouver si le rapport l'utilise).
- Traduction SE : même protocole (D23 à D26) ; aucun processus créé ni terminé après le départ.
- Relâchée à l'étape : route ouverte (H-02) et giratoire.
- Testée par : `tests/test_anneau.c` (traces calculées à la main, conservation de `N`), V2 cyclique sous `-DVERIFS`.
- Statut : proposée
- Décision liée (journal.md) : D29
