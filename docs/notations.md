# Notations

Toute grandeur du rapport ou du code figure ici avant d'être utilisée.

Nature : **paramètre** (fixé avant la simulation), **état** (évolue), **observable**
(calculée à partir des états).

| Symbole | Nom dans le code | Signification | Nature | Unité modèle | Unité physique | Décision |
|---------|------------------|---------------|--------|--------------|----------------|----------|
| `L` | `ROAD_LENGTH` | nombre de cellules de la route (provisoire : 50) | paramètre | cellule | m (× Δx) | D1 |
| `Δx` | — | longueur d'une cellule | paramètre | — | m | à fixer |
| `Δt` | — | durée d'un pas | paramètre | — | s | à fixer |
| `t` | — | temps discret | état | pas | s (× Δt) | |
| `x` | `x` | position de l'avant du véhicule | état | cellule | m | D14 |
| `v` | `v` | vitesse | état | cellule/pas | m/s | D14, D15 |
| `vmax` | `V_MAX` | vitesse maximale (provisoire : 5) | paramètre | cellule/pas | m/s | D15 |
| `a` | — | accélération (= 1) | paramètre | cellule/pas² | m/s² | D6, D14 |
| `l` | `length` | longueur du véhicule (= 1) | paramètre | cellule | m | D12, D14 |
| — | `active` | véhicule présent sur la route | état | booléen | — | D9 |
| `p` | — | probabilité du facteur aléatoire | paramètre | — | — | à décider |
| `ρ` | — | densité | observable | véh./cellule | véh./km | |
| `J` | — | débit | observable | véh./pas | véh./h | |
| `n` | — | nombre de voies (sens à préciser, voir consignes) | paramètre | — | — | consigne |
