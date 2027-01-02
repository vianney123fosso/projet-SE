# Tâche 13 — Finition trajectoires, échelle, ambulances et famine (Format 3 étapes pour DeepSeek / OpenCode)

> **Principe** : exécuter strictement **une étape à la fois**. Ne jamais passer à l'étape suivante tant que la commande de validation de l'étape en cours n'est pas verte.
> **Style imposé** : conserver exactement `maquette-giratoire.html` (fond `#EEF0ED`, panneau `#F8F9F7`, chaussée `#53575C`, Overpass, zéro néon/sombre).
> **Contraintes fixes** : C11 strict (`-Wall -Wextra -Werror -pedantic -std=c11`), zéro `#include <raylib.h>` dans `visu/source.c` et `visu/timeline.c`, `sim` ≡ `sim_proc`, `γ = 0` par défaut en CLI sur `--giratoire`, aucun commit ni `git push`.

---

## Étape 1 — Moteur SE, `cmdbus`, `obsbus` et documentation

**Fichiers autorisés** : `include/obs/{observ.h,cmdbus.h}`, `src/obs/{observ.c,cmdbus.c}`, `src/modele/{sim.c,giratoire.c}`, `docs/code_critique.md`, `SPEC.md`, `journal.md`. *(Ne pas toucher à `visu/render/` sauf adaptation minimale de compilation.)*

1. **Non-régression** : garder `γ = 0` par défaut en CLI sur `--giratoire` (aucun impact sur `S1–S6`).
2. **Ambulances actives sur `--giratoire` si `γ > 0` ou injection** :
   - Autoriser `VEH_CLASS_AMBULANCE` sur les branches et l'anneau du giratoire.
   - Si `priorite_ambulance == 1`, les véhicules devant l'ambulance sur branche ou anneau tentent de céder la voie (case adjacente libre).
3. **Nouvelles commandes `cmdbus`** (avec bandeaux `[CODE CRITIQUE SE : ...]`):
   - `CMD_SET_GAMMA` (`γ ∈ [0.0, 0.25]`)
   - `CMD_SET_PRIO_AMB` (`0` / `1`)
   - `CMD_INJECT_AMB` (injecte 1 ambulance à la prochaine entrée libre, sur giratoire ET `-k 2`)
4. **Métriques ambulance dans `obsbus`** :
   - Exposer `amb_arrivals`, `amb_exits`, `amb_avg_time`, `amb_active`, et un indicateur d'état **cession / inversion de priorité** (`amb_blocked` si ambulance ralentie `v <= 1` derrière un véhicule normal avec `priorite_ambulance == 0`, et flag `yielding` sur un véhicule qui cède le passage).
5. **Documentation** :
   - Mettre à jour `SPEC.md` et `journal.md` pour documenter : `CMD_RESET`, l'exclusion mutuelle `--garantie` / `--tolerante`, et les nouvelles commandes `CMD_SET_GAMMA`, `CMD_SET_PRIO_AMB`, `CMD_INJECT_AMB`.
   - Mettre à jour `docs/code_critique.md`.

**Validation obligatoire** : `make check` (`normal`, `verifs`, `debug`) et `make check-tache11` verts, `make visu` compile sans avertissement.

---

## Étape 2 — Trajectoires fluides (Bézier + tangente réelle) et échelle agrandie

**Fichiers autorisés** : `visu/render/` et `makefile`. *(Ne pas toucher à `src/`.)*

1. **Trajectoires naturelles à 60 FPS (zéro dérive en crabe)** :
   - **Entrée branche → anneau** et **sortie anneau → branche** : courbe de **Bézier cubique** contrainte par `(pos_départ, tangente_départ)` et `(pos_arrivée, tangente_arrivée)`.
   - **Changement de voie** (`int ↔ ext` ou `voie 0 ↔ voie 1`) : `smoothstep(u)` sur le décalage latéral pendant l'avancée longitudinale.
   - **Sur l'anneau** : suivi d'arc exact `(r(u), θ(u))` sur toute la longueur du pas (même si `v = 3..5`), jamais en corde droite.
   - **Orientation** : calculée sur la tangente réelle `atan2(dy/du, dx/du)`. En pause (`Espace`) ou pas-à-pas (`←`/`→`), figer `u = 1` sur le pas `t`.
2. **Agrandissement de la scène et des véhicules** :
   - **Giratoire** : agrandir le rond-point et la largeur des voies d'environ **+30 à +40 %** dans le cadre `1500×1000` (en rognant les marges vertes inutiles) pour des véhicules plus grands, strictement centrés dans leur voie, sans chevauchement à `40/40`.
   - **Route 2 voies (`-k 2`)** : appliquer le même habillage urbain que le giratoire (`#8DA468`, `#C8C4B8`, `#53575C`, `#F1F1EC`, arbres avec ombres). Dans `makefile`, régler `make demo-route2-amb` avec `-L 35 -g 0.08` pour des véhicules grands et lisibles.

**Validation obligatoire** : `make visu` compile sans avertissement et `make test` passe.

---

## Étape 3 — Visibilité ambulance, priorité/inversion, famine et dashboard

**Fichiers autorisés** : `visu/render/` et `visu/main.c`. *(Ne pas toucher à `src/`.)*

1. **Ambulance immanquable** :
   - Carrosserie blanche nette, bande latérale + croix rouge `#B3261E` sur le toit, **gyrophare bleu `#1D6BFF` / rouge `#E62020` clignotant (~6 Hz)** avec petit halo discret.
   - **Cession (`Priorité ambulance = Oui`)** : clignotant ambre actif sur les véhicules qui cèdent la voie.
   - **Inversion (`Priorité ambulance = Non` et `amb_blocked`)** : marqueur `#B3261E` près de l'ambulance + phrase `<h1>` (*« Inversion de priorité : ambulance bloquée »*).
2. **Famine franchement visible** :
   - Emprise ambre `#D97706` semi-opaque nette sous les véhicules en famine (`wait_steps >= 10`).
   - Étiquette pilule lisible (`#B86E00`, texte blanc gras, ex. `24 pas`) uniquement sur le **véhicule le plus ancien de chaque file bloquée**.
   - Phrase `<h1>` colorée en `#B86E00` (famine) ou `#B3261E` (interblocage) en précisant les zones concernées.
3. **Dashboard enrichi (style maquette intact)** :
   - Ajouter dans `Paramètres` : curseur `Ambulances (γ)` (`0,00–0,25`), interrupteur `Priorité ambulance` (`Oui`/`Non`), bouton `Injecter ambulance` (`CMD_INJECT_AMB`).
   - Afficher un compteur compact : `Ambulances : X sorties · moy. Y pas` + état priorité (`Active` / `Inversion`).

**Validation obligatoire** : `make visu`, `make check` (`normal`, `verifs`, `debug`) et `make check-tache11` verts.