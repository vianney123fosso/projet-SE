# Tâche 12 — Interface Raylib fidèle à `maquette-giratoire.html` et animation fluide

> **Sources de vérité absolues** : `docs/maquette/maquette-giratoire.html` (le code source HTML/SVG, qui fait foi) et `docs/maquette/Main.png` (son aperçu).
> **Objectif** : reproduire à l'identique cette interface et cette scène dans `visu/render/` (Raylib C11), puis y brancher la simulation réelle avec interpolation fluide entre deux pas.

---

## 0. Règles strictes (NON NÉGOCIABLES)

1. **Pars du code HTML/SVG fourni** (`docs/maquette/maquette-giratoire.html`). Ne redessine rien de mémoire ou à l'approximatif.
2. **Ne change ni les couleurs, ni les polices, ni les textes, ni les tailles, ni la disposition.** N'ajoute aucun élément décoratif, carte, ombre UI, néon ou dégradé absent de la maquette.
3. **Si quelque chose semble impossible ou incohérent en Raylib, arrête-toi et demande avant de modifier.**
4. **Isolation graphique** : aucun `#include <raylib.h>` hors de `visu/render/` et `visu/main.c`. `visu/source.c` et `visu/timeline.c` restent 100 % sans raylib.
5. **C11 strict (`D39`)**, `-Wall -Wextra -Werror -pedantic -std=c11`, non-régression `make check` (`sim` ≡ `sim_proc`).
6. **Économie de tokens** : ne lis pas `rapport/`, `donnees/`, `essais/`, `docs/archives/`, `visu/raylib/`. Aucun commit ni `git push`.

---

## 1. Spécification exacte à reproduire (extraite de `maquette-giratoire.html`)

### 1.1 Palette et typographie
- **Police** : `Overpass` (Regular 400 et Bold 700, chiffres tabulaires). Charger `visu/assets/Overpass-Regular.ttf` et `Overpass-Bold.ttf` si présents (avec repli propre sans crash sinon).
- **Couleurs UI** :
  - Fond principal : `#EEF0ED`
  - Panneau droit (`Paramètres`) : `#F8F9F7`
  - Texte principal : `#1D2226` ; texte secondaire : `#56606A`
  - Bordures séparatrices : `#D5D9D4` ; bordures boutons : `#B9BFB8`
  - Bouton actif : fond `#1D2226`, bordure `#1D2226`, texte `#FFFFFF`
  - Bouton `Arrêter` : fond `#FFFFFF`, bordure `#B3261E`, texte `#B3261E`
  - Switch `Oui` : pilule `36×20` `#1D2226` + rond blanc `16×16` à droite ; `Non` : `#8A9096` + rond à gauche.
- **Couleurs scène** :
  - Pelouse de fond : `#8DA468` ; 4 clairières elliptiques `#A89B73` (opacité `0,45`).
  - Trottoirs & îlots séparateurs : `#C8C4B8`
  - Chaussée : `#53575C` ; marquages : `#F1F1EC`
  - Îlot central : bordure `#C8C4B8` (`r=108`), herbe `#78975A` (`r=100`), 15 buissons en couronne (`r=84`, tous les `24°`, rayons `13/16/19`, couleurs `#4C7A3D`, `#6B9450`, `#3E6634`), terre `#B9A57E` (`r=66`), **banc de pierre segmenté** `#E4DCC8` (`r=55`, épaisseur `11`), **grand arbre central** avec ombre `#1F2D16` (`0,30`), tronc/branches `#6B4A2E`, feuillage 3 tons (`#2F5A2C`, `#4F8040`, `#76A556`).
  - **26 arbres périphériques** aux coordonnées et échelles exactes du SVG, chacun avec ombre portée `#1F2D16` (`0,25`) et feuillage `#3F6B35` / `#5C8A46` / `#7BA65A`.

### 1.2 Disposition exacte de la fenêtre
1. **Barre des 4 scénarios** (onglets texte, `min-height: 44px`, actif souligné `3px #1D2226`) :
   - `1. Fluide (G1+G2+AF)` · `2. Saturation / Famine` · `3. Interblocage 40/40 (Témoin)` · `4. Route 2 voies + Ambulance`
2. **Barre de commandes** (`min-height: 44px`, boutons `rx=6`) :
   - Gauche : `Pause (Espace)` · `←` · `→` · `−` · `<N> pas par seconde` · `+`
   - Droite : `Calque SE (X)` · `Graphes (H)` · `Paramètres (D)`
3. **Zone centrale (2 colonnes)** :
   - **Gauche** :
     - En-tête d'état : phrase d'état (`28px` Bold, dit ce qui se passe et où) + `Pas <t>` (`#56606A`) ; à droite 3 blocs compteurs (`Voie intérieure X / 40`, `Voie extérieure Y / 40`, `En attente V véhicules, P piétons`).
     - **Scène vectorielle** calée sur le repère `1500 × 1000` (centre `(750, 500)`) : 4 branches longues (chaussée `160`, trottoir `216`), **trottoirs et chaussée arrondis aux 4 coins** (courbe `830,215 → 1035,420`), anneau extérieur `r=215` (trottoir `r=243`), pointillé inter-voies `r=160`, ligne cédez-le-passage `r=211`, 4 îlots séparateurs pointus, 4 passages piétons zébrés (`y=250`, `y=750`, `x=500`, `x=1000`), flèches directionnelles. **Circulation à droite, anneau en sens antihoraire.**
     - **Légende** sous la scène : `Fluide : couleurs naturelles` · `Ralenti : feux stop allumés` · `○ Famine (≥ 10 pas)` · `✕ Interblocage` · `Piétons en attente : visibles aux passages`.
   - **Droite (`Paramètres`, `280px`, fond `#F8F9F7`)** :
     - 4 curseurs : `Arrivées de véhicules (α)`, `Freinage aléatoire (p)`, `Flux de piétons (β)`, `File maximale par voie (Q_max)`.
     - `Politique d'anneau` : `Garantie G1+G2` / `Tolérante (ε, H)` (mutuellement exclusifs via `cmdbus`).
     - `Arbitrage et priorités` : 5 interrupteurs (`Priorité anneau`, `Sortie : tour`, `Rabattement`, `Anti-famine`, `Règle C3 (piétons)`).
     - Actions : `Réinitialiser` · `Arrêter`.
4. **Bandeau inférieur des 4 courbes** (repliable par `H`, **sans** la mention « Tracés des courbes donnés à titre d'exemple ») :
   - `Débit` (`sorties/pas`) · `Occupation` (`int / ext %`) · `Files d'attente` (`véhicules`) · `Vitesse moyenne` (`cellules/pas`), tracés noirs `#1D2226` (`1,5px`) sur axe `#B9BFB8`, bornes et fenêtre de pas affichées en `#56606A`.

---

## 2. Ce qui est factice dans la maquette et doit devenir réel

1. **Positions et déplacements fluides (60 FPS)** :
   - Remplacer les animations CSS factices par les **vraies positions issues de `ObsFrame`**, interpolées de façon continue (`u ∈ [0, 1]`) entre le pas `t-1` et le pas `t` via l'identifiant stable du véhicule (`id` dans `ObsVeh` ; aucun chevauchement ni apparition/disparition brusque).
   - **Interpolation polaire `(r, θ)` sur l'anneau** (sens antihoraire, orientation tangente exacte, rayon lissé sur `r=185` ext / `r=135` int) et linéaire sur les 4 branches et sur la route 2 voies.
   - En pause (`Espace`) ou pas-à-pas (`←`/`→`), verrouiller `u = 1` sur l'état exact du pas `t`.
   - Prévoir un interrupteur/option de mouvement réduit (équivalent `prefers-reduced-motion`, ex. pas discrets sans interpolation si demandé).
2. **Véhicules, piétons et compteurs réels** :
   - Géométrie véhicule identique au `<g id="car">` (`46×24`, `rx=9`, ombre portée, vitres `#1C2A36`, phares `#FFF3B0`), couleur naturelle stable par `id` (`#E9ECEE`, `#2E3338`, `#9BA3AA`, `#8E2F35`, `#3E5C7E`, `#C9CDD1`).
   - Piétons dessinés exactement comme dans le SVG (ombre + épaules `r=7` + tête `r=3,5`) en attente aux passages et en traversée fluide.
3. **États SE non dessinés dans la maquette (à ajouter dans le même style)** :
   - **Ralenti (`VEH_ST_SLOW`)** : feux stop rouges `#FF3B30` allumés à l'arrière (`-X`).
   - **Famine (`VEH_ST_FAMINE`, `≥ 10` pas)** : contour `#B86E00` autour du véhicule + affichage discret du nombre de pas d'attente.
   - **Interblocage (`VEH_ST_DEADLOCK`)** : boucle bloquée surlignée en `#B3261E`, accompagnée d'une croix `✕` `#B3261E`.
   - **Ambulance (`VEH_CLASS_AMBULANCE`, scénario 4 `-k 2`)** : carrosserie blanche, bande/croix rouge `#B3261E` et **gyrophare bleu/rouge alterné** bien visible.
   - **Phrase d'état dynamique** : décrit clairement ce qui se passe et où (ex. *« Le trafic est fluide »*, *« Famine sur les entrées Est et Sud »*, *« Interblocage sur la voie intérieure (40 / 40) »*).
   - **Calque SE (`X`)** : sobre, cohérent avec la palette, met en évidence les zones critiques (entrées, passages piétons bloqués, anneau).
4. **Contrôles, courbes et raccourcis réels** :
   - Tous les boutons, curseurs, interrupteurs et les 4 onglets de scénarios sont fonctionnels (`cmdbus` + bascule de scénario), avec raccourcis `Espace`, `X`, `H`, `D`, `←`, `→`, `+`, `−`.
   - Les 4 courbes en bas tracent les vraies séries temporelles de la simulation.

---

## 3. Méthode d'exécution impérative (en 2 jalons validés)

1. **Jalon 1 (Maquette statique fidèle)** : reproduire d'abord la scène et l'interface exactes de `maquette-giratoire.html` dans `visu/render/` (avec `make visu` qui compile sans erreur) afin que l'utilisateur puisse comparer visuellement avec `Main.png` et valider.
2. **Jalon 2 (Branchement simulation)** : une fois le rendu validé, brancher les données réelles `ObsFrame` / `cmdbus` + interpolation 60 FPS, **un scénario à la fois** (`1` → `2` → `3` → `4`), en signalant à chaque fois toute différence par rapport à la maquette.

---

## 4. Critères de fin

1. `make check` vert (`normal`, `verifs`, `debug`) et `make visu` sans erreur ni avertissement.
2. Rendu visuel conforme à `Main.png` et `maquette-giratoire.html` sur les 4 scénarios, avec déplacement fluide sans chevauchement.
3. Résumé court (15 lignes max), aucun code dans le chat, aucun commit ni push.