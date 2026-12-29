# Critères de validation et méthode d'évaluation — version 2

Version 2 du 2026-12-11, réécrite à partir des critères retenus par Vianney.
D5 reste ouverte : ce fichier est une base de discussion, pas une décision.
Chaque modification par rapport à la version 1 est signalée par **[v2]** avec sa raison.

Pour chaque critère : ce qu'on mesure, comment, à quoi on compare, avec quelle
tolérance, et la source (passage localisé).

---

## 1. Ce qu'on valide

Trois niveaux (version 1 de ce document, revue du 11/12) :

- **N1 — validité du modèle** : le modèle reproduit-il ce qu'il prétend reproduire ?
- **N2 — correction de l'implémentation concurrente** : le programme calcule-t-il
  exactement le modèle décrit ?
- **N3 — performance** : que coûte la solution SE ?

Ce fichier porte sur N1. **[v2]** Les « vérifications de sûreté de base » de la
version 1 (absence de collision, conservation) passent en N2 : l'absence de collision
est une proposition démontrée à partir des règles (D15), donc la mesurer ne valide pas
le modèle, elle vérifie le code. C'est le filtre 1 appliqué à notre propre liste.
« Conservation du flux » devient **conservation du nombre de véhicules** :
arrivées = entrées + file + perdues, et entrées + placés = sorties + sur_route (D20, R20).
Sur une route ouverte, c'est le nombre de véhicules qui se conserve, pas le débit.

---

## 2. Filtres de validité d'un critère

Appert et Santen [appert-santen, §2.3] demandent trois qualités à un bon test :
simple à appliquer à de nombreux modèles, assez fin pour les distinguer, reconnu par
la communauté comme une propriété réelle du trafic. Ils notent que la troisième est la
plus difficile à obtenir.

**[v2]** La version 1 attribuait les trois filtres à Appert et Santen. Seuls F2 et F3
viennent d'eux. F1 est notre ajout, et leur première qualité manquait (F4).

1. **F1 — Non-tautologie** (notre ajout). Le critère ne mesure pas une propriété écrite
   dans les règles de transition (vérifier `v ≤ v_max` est un test du code). Il porte
   sur une propriété émergente.
2. **F2 — Discrimination** [appert-santen, §2.3]. Le critère rejette un modèle trop
   simple et départage deux modèles qui se ressemblent en apparence.
3. **F3 — Fait reconnu** [appert-santen, §2.3]. Le critère porte sur un fait observé
   dans les mesures du trafic et admis par la communauté.
   **[v2]** Les « lois physiques strictes » (conservation, absence de collision) sortent
   de F3 : ce sont des propriétés démontrées, traitées en N2. Les garder ici
   contredirait F1.
4. **F4 — Simplicité de mise en œuvre** [appert-santen, §2.3]. Le critère s'applique
   avec un capteur virtuel et des moyennes, sans instrumentation propre à un modèle.

---

## 3. Conditions de mesure

**[v2]** Section ajoutée. Sans elle, les critères ne sont pas comparables aux données.

- **Capteur virtuel.** Position fixe. Knospe et al. mesurent après la mise à jour des
  vitesses et avant le déplacement [knospe2004, introduction et §III].
- **Agrégation.** Moyennes sur environ une minute avant toute comparaison avec les
  mesures de terrain [appert-santen, §3.2].
- **Densité locale.** Calculée par ρ = J / v à partir du débit et de la vitesse moyenne
  au capteur [appert-santen, §2.1 ; knospe2000].
- **Unités physiques.** Il faut Δx et Δt (point Q3). À titre d'exemple sourcé, Knospe et
  al. utilisent pour NaSch une cellule de 7,5 m et un pas de 1,2 s [knospe2004].
- **Géométrie.** Toutes les données ci-dessous viennent d'autoroutes allemandes.
  Knospe et al. testent sur un anneau périodique d'au moins 10 000 cellules
  [knospe2004]. Notre objet est un giratoire urbain : voir Q2.

---

## 4. Critères candidats

| ID | Échelle | Critère | Ce qu'il mesure | Ce que disent les sources | NaSch de base |
|----|---------|---------|-----------------|---------------------------|---------------|
| C-a | macro | Diagramme fondamental J(ρ) | débit en fonction de la densité, moyennes d'une minute | test de cohérence globale utilisé par Knospe et al. [knospe2004, §II.A] | reproduit la branche libre |
| C-b | macro | Corrélation croisée cc(ρ, J) | lien temporel entre densité et débit au capteur | voir §4.1 | cc négatif dans la plage de densité du synchronisé ; ne reproduit pas les deux phases congestionnées [knospe2004, §V.A] |
| C-c | micro | Distribution des temps intervéhiculaires P(t_h) | écart temporel entre véhicules consécutifs | voir §4.2 | aucun t_h inférieur à un pas de temps [knospe2004, §V.A ; knospe2000] |
| C-d | micro | Relation vitesse–distance v(d) | vitesse moyenne pour une distance donnée, selon le régime | en synchronisé, la vitesse à distance donnée dépend fortement de la densité [knospe2002, §IV] | dépendance en densité très faible [knospe2004, §V.A] |
| C-e | micro | Décélérations fortes | fréquence des décélérations au-delà d'un seuil physique | voir §4.3 | freinage instantané jusqu'à l'arrêt [appert-santen, §3.1] |
| C-f | macro | **[v2]** Bouchons : vitesse de remontée et débit de sortie | vitesse du front aval d'un bouchon ; débit en sortie de bouchon | remontée à 15–18 km/h selon Appert et Santen, d'après Kerner [appert-santen, §2.1] ; rapport débit maximal / débit de sortie ≈ 1,5 [knospe2004, §II.B] | débit de sortie égal au débit maximal [knospe2004, §V.A] |
| C-g | spécifique | Attente aux entrées et famine | voir §4.4 | voir §4.4 | sans objet |

**[v2]** C-f est ajouté. Il figurait déjà dans la version 1 de ce document (C4) et Knospe et al.
l'utilisent dans leur test. Il est très discriminant pour NaSch.

### 4.1 Corrélation croisée

Définition de Neubert et al. [neubert1999, éq. (3), §V.A] :

    cc_{x,y}(τ) = ( ⟨x(t) y(t+τ)⟩ − ⟨x(t)⟩⟨y(t+τ)⟩ )
                  / ( √(⟨x²(t)⟩ − ⟨x(t)⟩²) · √(⟨y²(t)⟩ − ⟨y(t)⟩²) )

avec x = ρ et y = J. Appert et Santen écrivent la même chose avec
Δ_A = √(⟨A²⟩ − ⟨A⟩²) au dénominateur [appert-santen, éq. (1) et (2)].

**[v2]** La version 1 écrivait √Δρ · √Δj. Avec Δ défini comme chez Appert et Santen
(déjà une racine), cela fait une racine de trop. Il faut soit écrire Δρ · Δj, soit
définir Δ comme une variance.

Valeurs observées :
- cc ≈ 1 en écoulement libre et dans les bouchons larges, cc ≈ 0 en écoulement
  synchronisé [neubert1999, légende de la Fig. 11 ; knospe2004, §II.A] ;
- seuil utilisé : cc ≈ 0 pour le synchronisé, cc > 0,7 pour les bouchons
  [knospe2004, §V.C].

**[v2]** cc ne sépare pas trois phases à lui seul : libre et bouchon donnent tous deux
cc ≈ 1. Le libre se distingue par la vitesse moyenne (Knospe et al. classent en
écoulement libre les moyennes d'une minute au-dessus de 90 km/h [knospe2000]). Et cc
classe des états à partir de séries mesurées. C'est une identification statistique,
pas une preuve mathématique de l'existence des phases.

### 4.2 Temps intervéhiculaires

Définition en simulation : t_h = d / v (pour v > 0), avec d la distance au véhicule précédent et v la
vitesse [knospe2004, §III].

**[v2]** À accorder avec nos notations : l'écart de la phase 2 (`x_m − x − 1`) compte les
cellules libres. La distance d'avant à avant vaut écart + l. Il faut choisir laquelle
entre dans t_h. On suit la source : distance au véhicule précédent, à préciser en
cellules.

Faits empiriques :
- la distribution s'annule vers 0,2 s, de l'ordre du temps de réaction d'un conducteur
  [appert-santen, §2.2] ;
- en écoulement libre, maximum vers 0,68 s ; en synchronisé, maximum déplacé vers
  1,3 s et petits temps supprimés [knospe2002, §III et §IV].

**[v2] Correction principale.** La version 1 disait que NaSch « autorise des véhicules
collés à pleine vitesse », c'est-à-dire des t_h trop courts. Les sources disent
l'inverse : NaSch ne produit aucun temps intervéhiculaire inférieur à l'unité de temps
[knospe2004, §V.A]. Avec Δt = 1,2 s, aucun t_h n'est sous 1,2 s, alors que près d'un
conducteur sur quatre passe sous le seuil de 1 s dans les mesures [neubert1999, §III]. Knospe et al. ajoutent qu'on ne peut pas reproduire à
la fois la coupure aux petits temps et la vitesse de remontée des bouchons
[knospe2004, §V.A]. Le critère reste discriminant, mais dans ce sens.

### 4.3 Décélérations fortes

NaSch permet de freiner instantanément jusqu'à l'arrêt [appert-santen, §3.1]. C'est
notre décision D7. Des modèles à décélération limitée existent [lee2004].

**[v2]** Le seuil « Δv ≤ −2 en un pas » dépend de Δx et Δt. Avec Δx = 7,5 m et
Δt = 1,2 s, il vaut 2 × 7,5 / 1,2² ≈ 10,4 m/s². Le seuil doit être fixé en m/s², avec
une source sur les décélérations réelles (à trouver), puis converti.

**[v2]** Avec D7 en vigueur, notre modèle échoue à ce critère par construction. Ce
n'est pas une tautologie (la fréquence des freinages forts dépend de la densité), mais
le résultat est connu d'avance. Voir Q1.

### 4.4 Attente aux entrées et famine

**[v2]** Deux choses distinctes :
- **Absence de famine** : propriété du protocole d'insertion, à **démontrer** au
  chapitre SE. Une simulation finie ne peut pas prouver qu'aucune branche n'attendra
  indéfiniment, elle peut seulement en montrer un contre-exemple.
- **Distribution des temps d'attente** : observable, mesurée par branche. Elle sert à
  évaluer l'équité, pas à prouver l'absence de famine.

Références propres aux giratoires (à lire avant usage) :
- Fouladvand et al. étudient en automate cellulaire le retard par branche sur un
  giratoire au croisement de deux rues perpendiculaires, avec cession de passage à
  l'entrée [fouladvand2004]. C'est un modèle, pas une mesure de terrain.
- Les modèles de capacité par acceptation de créneau reposent sur la distribution des
  intervalles sur l'anneau ; la loi M3 de Cowan y est usuelle, et Vasconcelos et al.
  en calibrent les paramètres sur des giratoires portugais [vasconcelos2012]. Piste
  pour un critère C-h : capacité d'entrée en fonction du débit de l'anneau. Formule à
  lire dans la source avant tout usage.

---

## 5. Protocole et mesures d'écart

1. **Comparaison contrôlée.** Mêmes conditions initiales et aux limites, même capteur,
   même agrégation pour le modèle témoin et le modèle étudié.
2. **Écarts sur les courbes** (J(ρ), v(d)) : RMSE ou MAE.
3. **Écarts sur les distributions** (P(t_h)) : test de Kolmogorov-Smirnov ou divergence
   de Kullback-Leibler.

**[v2]** Les tests 2 et 3 demandent des données de référence. On n'a pas de données
brutes, seulement des figures publiées. Options : (a) critères qualitatifs chiffrés
(position de la coupure, du maximum) ; (b) distributions paramétriques publiées (par
exemple M3 calibrée) ; (c) numérisation des figures, imprécise. À trancher avant de
lancer une simulation. La règle de la version 1 de ce document s'applique : tolérance écrite
avant la mesure.

---

## 6. Points à trancher

- **Q1 — Quel modèle valide-t-on ?** Les décisions en vigueur (D4, D6, D7, D12)
  définissent NaSch. Le protocole de la version 1 vise à « prouver la supériorité de
  notre modèle » sur NaSch. Il faut donc soit (a) valider NaSch et documenter ses
  limites avec ces critères, soit (b) construire un modèle qui lève certaines limites
  (temps courts, freinage, synchronisé), NaSch restant le témoin. L'option (b)
  correspond à l'objectif de construire nos propres modèles, mais elle remet en cause
  D7 et peut-être D6.
- **Q2 — Référence empirique pour un giratoire.** Les critères C-b à C-f viennent de
  données d'autoroute sans bretelles [knospe2002]. Sur l'anneau d'un giratoire, les
  vitesses sont faibles et les distances courtes. Il faut décider quels critères
  restent pertinents, et sur quelles portions (branches d'approche, anneau).
- **Q3 — Δx et Δt**, nécessaires pour C-c, C-e et C-f.
- **C-h** — capacité d'entrée : à retenir ou non.

## Sources

Clés de `references.bib`. Passages lus : Appert, Santen 2001 (§2.1–2.3, §3.1–3.2) ;
Neubert et al. 1999 (§III, éq. (3), Fig. 11) ; Knospe et al. 2000 ; Knospe et al. 2002
(§III–IV) ; Knospe et al. 2004 (§II, §III, §V.A, §V.C). Fouladvand et al. 2004 et
Vasconcelos et al. 2012 : résumé seulement.