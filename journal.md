# Journal des décisions du rapport

Tenu par Claude dans la conversation « rédaction du rapport ». Vianney décide ; une
décision n'est « en vigueur » qu'après son accord explicite.

Série `R` : décisions prises pendant la rédaction du rapport. Elle est distincte de la
série `D` de `journal.md` (dépôt), pour éviter les doublons avec la conversation de suivi
des tâches. Une décision `R` qui touche le modèle est reportée dans `journal.md` par la
conversation de suivi des tâches.

Statuts : `proposée`, `en discussion`, `en vigueur`, `rejetée`, `remplacée par Rxx`.

---

## R1 — Rôle du rapport
- Date : 2026-12-11
- Énoncé : le rapport est le document scientifique du projet. Il ne communique pas
  directement avec le code ; le lien avec le code passe par le suivi des tâches. Il
  porte sur les postulats, les hypothèses, leurs démonstrations, la construction de nos
  propres modèles et le passage au problème de SE.
- Conséquence : les décisions prises ici orientent le code, pas l'inverse. Le chapitre
  « implémentation et résultats » est retiré du plan.
- Statut : en vigueur (Vianney, 2026-12-11).

## R2 — Plan du rapport
- Date : 2026-12-11
- Énoncé : 1 Introduction ; 2 Cadre de travail ; 3 Objets de base et postulats ;
  4 Dynamique sur une voie ; 5 Modèles complémentaires ; 6 Passage au problème de SE ;
  7 Validation ; 8 Conclusion et limites ; annexes : démonstrations, registre des
  décisions, registre des hypothèses.
- Support : `main.tex`.
- Statut : en vigueur comme base de travail (Vianney a demandé le `main.tex` sur ce
  plan) ; la liste des modèles du chapitre 5 reste à confirmer.

## R3 — Tenue du journal
- Date : 2026-12-11
- Énoncé : Claude tient ce journal ; série `R` séparée de la série `D`.
- Statut : tenue du journal en vigueur (Vianney) ; préfixe `R` choisi par Claude,
  à confirmer.

## R4 — Règle des sources
- Date : 2026-12-11
- Énoncé : aucune référence ni formule sans source vérifiée. Une source est citée pour
  un résultat précis seulement si le passage a été lu et localisé (statuts de
  `docs/sources.md`).
- Statut : en vigueur (Vianney).

## R5 — Critères de validation : base de travail
- Date : 2026-12-11
- Énoncé : la discussion de D5 part du fichier de critères de Vianney. La liste est
  extensible. Le fichier est réécrit à côté (`criteres_validation.md`).
- Statut : en discussion.

## R6 — Priorités et répartition des rôles
- Date : 2026-12-11
- Énoncé : la partie prioritaire du rapport est la définition mathématique des
  objets, la démonstration et la justification de l'apparition des problèmes de SE,
  les solutions proposées, les décisions et les hypothèses. La recherche, les
  propositions, les justifications, les démonstrations et les modèles sont
  principalement le travail de Vianney. Claude rédige, apporte son expertise, corrige,
  précise, propose des idées et recadre.
- Conséquence : dans `main.tex`, ce que Claude propose sans validation est marqué
  « À valider » ; les démonstrations restant à faire sont des « énoncés à démontrer ».
- Statut : en vigueur (Vianney).

## R7 — Première rédaction : ce qui est déjà décidé
- Date : 2026-12-11
- Énoncé : chapitres 3 et 4 rédigés à partir des décisions en vigueur D1–D22
  (D18–D22 : spécification de la phase 2, validée). Rapport découpé en un fichier par
  chapitre (`chapitres/`) pour Overleaf.
- Statut : à relire par Vianney.

## R8 — Problème du rapport
- Date : 2026-12-11
- Énoncé : à ressources fixes, trouver une politique d'accès qui fait fonctionner le
  système à plein régime avec un grand nombre de processus concurrents, sans ajouter
  de ressources ni réduire le nombre de processus, en respectant : (E1) sûreté (pas de
  collision, pas d'interblocage), (E2) absence de famine, (E3) permissivité maximale,
  (E4) débit maximal. Les règles de circulation, choisies pour leur réalisme, sont
  relues comme une politique gloutonne et locale ; elles ne sont pas présentées comme
  motivées par le problème.
- Thèse : la politique gloutonne est sûre sur une voie ; au giratoire, elle peut
  mener à l'interblocage dès qu'une sortie peut être bloquée, en particulier par les
  piétons ; on construit une politique d'accès qui l'évite au moindre coût.
- Statut : en vigueur (Vianney, proposition validée le 11/12).

## R9 — Nombre n
- Énoncé : n = nombre de branches du giratoire (chacune avec une entrée et une
  sortie) ; n = 4 pour les graphes et les simulations.
- Statut : en vigueur (Vianney).

## R10 — Écart et écart utile
- Énoncé : l'écart d est le nombre de cellules vides entre un véhicule et son meneur
  (+∞ pour le véhicule de tête). L'écart utile g = min(d, v_max) est la partie de
  l'écart utilisable en un pas ; c'est lui qui se lit sur la grille (D18). v_max est
  un paramètre ; 5 n'est qu'une valeur de simulation.
- Raison : la définition précédente appelait « écart » une grandeur plafonnée, qui ne
  correspond pas à l'écart au sens courant (remarque de Vianney).
- Statut : en vigueur.

## R11 — Piétons
- Énoncé : les piétons traversent sur des passages situés sur chaque branche, juste
  avant le giratoire. Une cellule de passage est une ressource disputée par véhicules
  et piétons. Famine des piétons, famine des véhicules et blocage des sorties sont à
  prendre en compte ; le blocage des sorties par les piétons est la cause
  d'interblocage retenue.
- Statut : en vigueur (principe) ; géométrie, priorité et loi des arrivées de piétons
  à décider.

## R12 — Justification des lois probabilistes
- Énoncé : arrivées de véhicules = processus de Bernoulli de paramètre α (binomiale
  pour le nombre d'arrivées, géométrique sans mémoire pour les intervalles, équivalent
  discret de Poisson). Pas de loi de probabilité sur les vitesses : le hasard porte
  sur le comportement (ralentissement aléatoire p) ; loi normale non retenue.
- Sources : MIT OCW RES.6-012, cours 21–22 ; Vasconcelos et al. 2012 (loi
  exponentielle, limites, loi M3) ; Chowdhury et al. 2000, §8 (rôle de p).
- Statut : en vigueur ; raisons du rejet de la loi normale à valider.

## R13 — Mode de validation
- Énoncé : chaque réponse de Claude se termine par une fiche de 3 à 5 décisions avec
  recommandation ; Vianney répond par lettres. Les propositions de Claude restent
  « proposées » (marquées « À valider ») tant que Vianney n'a pas répondu. Travail
  par lots (une étape du plan = un lot), au plus trois points à vérifier par lot.
- Statut : en vigueur (Vianney, 11/12, réponse 1A).

## R14 — Exécution concurrente sur une voie
- Énoncé : intégrer au chapitre 6 les deux contre-exemples à partir de C* : condition
  de course (résultat différent du modèle) et écriture vue à moitié (collision).
  Ajout par Claude, à valider : lemme des écritures disjointes et proposition « deux
  phases et une barrière suffisent sur une voie ».
- Statut : contre-exemples en vigueur (réponse 2A) ; lemme et proposition proposés.

## R15 — D9 relâchée aux sorties du giratoire
- Énoncé : une sortie du giratoire peut être bloquée, en particulier par un passage
  piéton occupé. La voie unique reste ouverte. À reporter dans `journal.md`.
- Statut : en vigueur (réponse 3A).

## R16 — Paramètre p
- Énoncé : p reste un paramètre ; les résultats sont étudiés pour plusieurs valeurs
  de p, documentés au chapitre validation.
- Statut : en vigueur (réponse 5).

## R17 — Absence de famine (E2)
- Énoncé : (a) dans le modèle, attente finie avec probabilité 1 ; (b) la politique
  garantit une attente bornée au sens des SE (borne sur le nombre de passages des
  autres avant soi). Une borne en temps est impossible dès que p > 0 (remarque
  ajoutée au §6.2).
- Statut : en vigueur (réponse 1B).

## R18 — Anneau à deux voies
- Énoncé : l'anneau a deux voies dès la géométrie du giratoire (lot C). Les résultats
  sur voie unique (ch. 3–4) restent la base.
- Statut : en vigueur (réponse 2B).

## R19 — Taille de l'anneau
- Énoncé : s cellules par voie entre deux branches consécutives, N = n·s ; s est un
  paramètre.
- Statut : en vigueur (réponse 3A).

## R20 — Passages piétons
- Énoncé : un passage par branche, traversant la voie d'entrée et la voie de sortie,
  juste avant l'anneau ; P_k = {(E,k,L_e−1−δ), (S,k,δ)}.
- Statut : en vigueur (réponse 4A) ; valeur de δ proposée : 1.

## R21 — Destinations
- Énoncé : destination tirée uniformément parmi les n − 1 autres branches.
- Statut : en vigueur (réponse 5A).

Lot C rédigé (§5.3) : définitions de l'anneau, des branches, du graphe des
déplacements, des itinéraires, des cellules disputées ; lemme « les cycles sont sur
l'anneau » et corollaire sur les attentes circulaires ; figure pour n = 4. Proposé :
H10 (même nombre de cellules sur les deux voies), H11 (entrées et sorties par la voie
extérieure), sortie avant entrée sur chaque branche, δ = 1.

Cohérence avec le code : SPEC_phase3 (proposée) introduit D23–D28 ; D25 (pas en deux
phases avec barrière) et D26 (parent seul écrivain de la grille) réalisent la
proposition 6.4. Inscrites au registre (annexe B) comme proposées.

## R22 — Propositions géométriques validées
- Énoncé : H10 (même nombre de cellules sur les deux voies), H11 (entrées et sorties
  par la voie extérieure), sortie juste avant l'entrée sur chaque branche, δ = 1.
- Statut : en vigueur (réponse 1A).

## R23 — Changement de voie
- Énoncé : référence = voie selon la destination (voie intérieure pour aller à deux
  branches ou plus, retour sur la voie extérieure avant la sortie). Plusieurs
  stratégies seront implémentées et mesurées dans la simulation.
- Statut : en vigueur (réponse 2A).

## R24 — Règle d'entrée
- Énoncé : référence = on entre si la cellule d'entrée et les v_max cellules qui la
  précèdent sur la voie extérieure sont libres. Plusieurs stratégies seront
  implémentées et mesurées.
- Statut : en vigueur (réponse 3A).

## R25 — Sortie occupée
- Énoncé : deux approches traitées dans le rapport et implémentées : (naïve) attendre
  sur l'anneau devant la sortie ; (tour de plus) refaire un tour. Comparaison par la
  famine globale ; le choix se fera après mesure.
- Statut : en vigueur (réponse 4).

À discuter avant de revenir au rapport : modèle mathématique de l'interblocage
proposé par Vianney (états bloqués, états bloquants, dénombrement).

## R26 — Pistes écartées
- Énoncé : algèbre (max,+), BDD/CUDD et « réserve de vide » écartés du modèle de
  l'interblocage.
- Statut : en vigueur (réponse 2A).

## R27 — Réseaux de Petri
- Énoncé : un modèle par réseau de Petri (places = cellules libres/occupées,
  siphons ; Ezpeleta, Colom, Martínez 1995) est ajouté aux modèles complémentaires
  du chapitre 5.
- Statut : en vigueur (réponse 3B).

## R28 — Ordre du lot D
- Énoncé : commencer par le dénombrement des blocages minimaux pour n = 4.
- Statut : en vigueur (réponse 4B) ; dépend du cadre de l'interblocage, en discussion
  (réponse 1B).

## R29 — Priorité au passage piéton (Q13)
- Date : 2026-12-13
- Énoncé : un piéton engagé est prioritaire. Il ne s'engage sur une moitié du passage
  que si aucun véhicule ne l'occupe ; un véhicule qui veut passer sur une moitié
  occupée par un piéton attend.
- Statut : en vigueur (réponse 2A) ; source sur la règle réelle à trouver.

## R30 — Débit de sortie d'un bouchon
- Date : 2026-12-13
- Énoncé : le résultat observé côté code (revue du 12/12 : débit de sortie d'un
  bouchon égal à v_max/(v_max + 1) à p = 0) est ajouté au chapitre 4 comme énoncé à
  démontrer. Vianney démontre, Claude rédige.
- Statut : en vigueur (réponse 3A).

## R31 — Véhicule prioritaire
- Date : 2026-12-17
- Énoncé : un véhicule prioritaire est un véhicule d'urgence, que les autres doivent
  laisser passer en s'écartant. Parallèle SE visé : l'inversion de priorité (un
  véhicule prioritaire bloqué derrière un véhicule ordinaire qui ne peut pas
  s'écarter).
- Conséquence : relâche D12 (véhicules identiques) : deux classes de véhicules. La
  classe est un paramètre du véhicule, pas une variable d'état (compatible avec D14).
  À reporter dans `journal.md`. La règle de cession se fixe avec la définition de la
  priorité.
- Statut : en vigueur (réponse 1A).

## R32 — Le modèle central, fil du rapport
- Date : 2026-12-17
- Énoncé : chaque étape (priorité, route à deux voies, carrefour) est rédigée comme
  une extension du modèle central : ce qu'elle ajoute à l'état, aux transitions et
  au graphe d'attente.
- Statut : en vigueur (réponse 3A). Le cadre du modèle central restait à valider
  (décision 1 de la proposition du 13/12) ; validé en partie le 27/12 (R38, R39).

## R33 — Route à deux voies
- Date : 2026-12-17
- Énoncé : la route droite à deux voies fait l'objet d'une nouvelle section du
  chapitre 4, avant le giratoire. Les premiers conflits y apparaissent ; la priorité
  y est définie.
- Statut : en vigueur (réponse 4A).

Lot D (proposition du 13/12 : cadre, T1, T2, familles de blocages, S1 à S3) : en
discussion. Décisions 1 (cadre) et 3 (changement de voie) à trancher avant la section
deux voies ; décisions 2 (règle du passage), 4 (admission sur l'anneau) et 5 (E3) au
moment du carrefour.

## Reprise du 27/12 (source : `reprise_2026-12-27.md`, seuls les points « validé »)

## R34 — Priorité et échéance
- Date : 2026-12-27
- Énoncé : priorité au rapport ; échéance vers le 07/01/2027.
- Statut : en vigueur.

## R35 — Méthode
- Date : 2026-12-27
- Énoncé : démontrer rigoureusement ; ce qu'on ne sait pas démontrer est mesuré en
  comparant plusieurs approches et présenté comme mesuré. Règles locales (voisins
  proches, objectif proche) plutôt que politiques macroscopiques.
- Statut : en vigueur.

## R36 — Justification des règles
- Date : 2026-12-27
- Énoncé : chaque règle de NaSch est expliquée et justifiée par le cadre, avec le
  comportement de processus correspondant. Arguments retenus : accélération bornée
  (repartir, vider un bouchon), freinage à l'écart (pas de collision, règle locale),
  déplacement simultané, aléa (réalisme et robustesse ; il n'aide ni la sûreté ni le
  débit).
- Remarque de Claude : la redémarrabilité vient de l'augmentation de la vitesse, pas de
  sa borne ; le rapport le dit ainsi (à valider).
- Statut : en vigueur.

## R37 — Mise à jour synchrone
- Date : 2026-12-27
- Énoncé : le sujet est traité dans le rapport (D13 inchangée).
- Statut : en vigueur.

## R38 — Modèle central
- Date : 2026-12-27
- Énoncé : le graphe des états est une définition, jamais construit ; le graphe
  d'attente est l'outil. Présentation : le premier dit ce qu'est un blocage, le second
  le reconnaît, un théorème relie les deux.
- Conséquence : le petit programme d'exploration du graphe des états proposé le 13/12
  n'est pas retenu (lecture de Claude, à corriger si besoin).
- Statut : en vigueur.

## R39 — « Inéluctable »
- Date : 2026-12-27
- Énoncé : état à partir duquel le blocage est certain ; seuls ces états sont à interdire.
- Statut : en vigueur.

## R40 — Deux politiques en concurrence
- Date : 2026-12-27
- Énoncé : garantie (aucun blocage) et tolérante (refus seulement si la probabilité du
  blocage dépasse ε), présentées comme un résultat, comparées en débit, refus, blocages.
- Statut : en vigueur. La définition précise de la version garantie n'est pas arrêtée (Q18).

## R41 — Feux rouges
- Date : 2026-12-27
- Énoncé : mis de côté, sauf nécessité.
- Statut : en vigueur.

## R42 — Deux voies et véhicule prioritaire
- Date : 2026-12-27
- Énoncé : restent dans le plan (rapport et code). La voie découle de la destination ;
  sur la route, on ne change de voie que pour laisser passer un prioritaire. Le véhicule
  devant l'ambulance hérite de sa priorité, prend la case voisine, puis reste prioritaire
  pour revenir à sa voie.
- Statut : en vigueur.

## R43 — Trois règles de l'ambulance
- Date : 2026-12-27
- Énoncé : (1) priorité dans un petit voisinage sur son chemin immédiat, héritage, aucune
  réservation ; (2) case disputée : l'ambulance d'abord, entre ambulances la plus avancée
  puis le plus petit numéro, sans arbitre ; (3) avant de céder, vérifier localement qu'on
  ne ferme pas un cycle d'attente, sinon ne pas bouger.
- Statut : en vigueur « pour l'instant », à mesurer.

## R44 — Ordre de reprise
- Date : 2026-12-27
- Énoncé : rapport mis à jour en commençant par la justification des règles, la mise à
  jour synchrone et le modèle central ; la définition de la version garantie est le
  premier point à valider.
- Statut : en vigueur (message du 27/12).

## R45 — « Inéluctable » au pire des aléas
- Date : 2026-12-28
- Énoncé : un état est interdit quand, quoi que décide la politique, il existe des aléas
  qui mènent au blocage. C'est la définition de la version garantie. Précise R39.
- Statut : en vigueur (réponse 1A).

## R46 — Règle candidate au passage piéton
- Date : 2026-12-28
- Énoncé : un véhicule ne termine son déplacement sur le passage que si la case suivante
  est libre. Adoptée comme candidate, à mesurer.
- Statut : en vigueur, à mesurer (réponse 2A).

## R47 — Rotation simultanée
- Date : 2026-12-28
- Énoncé : la remarque reste dans le rapport ; le remède n'est pas retenu.
- Statut : en vigueur (réponse 3A).

## R48 — Suite
- Date : 2026-12-28
- Énoncé : rédiger la route à deux voies et l'ambulance.
- Statut : en vigueur (réponse 4A). Rédigé en §4.9 ; la formalisation est proposée
  (Q26). Le chapitre 4 est renommé « Dynamique sur la route ». La nouvelle hypothèse
  « deux voies de même sens » prend le numéro H10 ; les H10 et H11 de R22 deviennent
  H11 et H12.

## Rapport mis à jour le 28/12
§4.5 (règles), §4.6 (synchrone), §4.8 (modèle central) ; §5.4 (règles R23–R25, R29) ;
§6.5 (blocage à 2δ+3 usagers) ; §6.6 (deux politiques) ; registre R22–R44. Les
rédactions de Claude y sont marquées « À valider ». Mesures refaites par Claude
(`mesures/mesures.py`) : entrée 0,500 / 0,474 / 0,403 / 0,303 ; sortie de bouchon
0,833 / 0,667 / 0,469 / 0,321 pour p = 0 / 0,1 / 0,3 / 0,5.

---

## R49 — Géométrie à deux voies
- Date : 2026-12-28
- Énoncé : chaque branche a deux files qui entrent et deux files qui sortent. On modélise
  un sens à la fois, deux voies de même sens ; le changement de voie se fait entre elles.
  Une ambulance qui entre et une qui sort suivent la même règle.
- Statut : en vigueur (Vianney ; réponse 1A). Le raccordement à l'anneau reste à fixer.

## R50 — Céder est obligatoire
- Date : 2026-12-28
- Énoncé : tout véhicule qui voit une ambulance derrière lui dans son voisinage a pour but
  temporaire de libérer sa case, sans aléa. Héritage depuis l'ambulance seule, dans un
  rayon r = v_max (réponse 3A).
- Statut : en vigueur ; r = v_max comme paramètre de mesure reste à confirmer.

## R51 — Vitesse de l'ambulance
- Énoncé : même v_max que les autres véhicules.
- Statut : en vigueur (Vianney, 28/12).

## R52 — Retour sur la voie
- Énoncé : le retour sur la voie d'origine est prioritaire.
- Statut : en vigueur (Vianney, 28/12).

## R53 — Changement de voie en diagonale
- Date : 2026-12-28
- Énoncé : le changement de voie fait avancer.
- Statut : en vigueur (réponse 2B). Formule proposée : v' = min(v+1, v_max, g, g').

## R54 — Suite
- Énoncé : le giratoire, avec ses règles écrites comme transitions.
- Statut : en vigueur (réponse 4A).

## Décisions du 28/12, proposées et non validées
- Retour quand l'ambulance a dépassé et que la case voisine est libre à t ; héritage éteint
  après le retour.
- État augmenté de la voie et d'un indicateur « en train de céder ».
- Vitesses synchrones ; le parent arbitre la case voisine : ambulance, héritier, plus
  avancé. Compatibilité avec D26 à vérifier côté code.

## R55 — Céder : aléa et borne de changement
- Date : 2026-12-28
- Énoncé : seule la décision de céder est sans aléa ; le véhicule garde p. La vitesse de
  changement reste bornée par l'écart sur les deux voies (formule de R53 adoptée).
- Statut : en vigueur (réponses 1A, 3A).

## R56 — Véhicule rangé
- Énoncé : limité à v_max − 1 tant que l'ambulance ne l'a pas dépassé.
- Statut : en vigueur (réponse 2A). Répond à Q28.

## R57 — Bloc « proposé » du 28/12
- Énoncé : les points de la section précédente (r = v_max paramètre, retour, indicateur de
  cession, départage de la case) passent en vigueur ; compatibilité D26 à vérifier côté code.
- Statut : en vigueur (réponse 5A).

## Brief de corrections du 28/12 (validé par Vianney)

## R58 — Événements contrôlés et subis
- Énoncé : subis = arrivées (véhicules, classe, destinations, piétons), ralentissements.
  Contrôlés = entrée sur l'anneau (C1), changement de voie sur l'anneau (C2), passage
  piéton (C3). Sorties non retenues : choix, non démontré.
- Statut : en vigueur.

## R59 — Graphe d'attente et blocage
- Énoncé : les règles de garde créent des arcs ; B et B_cyc sont distincts. L'ancien
  énoncé « x dans B implique un cycle » est réfuté sous R24 (contre-exemple) et remplacé
  par deux propositions.
- Statut : en vigueur.

## R60 — Raccordement à l'anneau (ferme Q30)
- Énoncé : file de droite vers la voie extérieure, file de gauche vers l'intérieure en
  traversant ; sorties par la voie extérieure seulement.
- Statut : en vigueur.

## R61 — Modèle des piétons
- Énoncé : sans refuge, deux flux par branche, Bernoulli β, file bornée, vagues de durée τ_p.
- Statut : en vigueur.

## R62 — Décalage latéral
- Énoncé : si g = 0, décalage sans avancer. Amende R55 (réponse 3A du 28/12).
- Statut : en vigueur.

## R63 — Héritage non transitif
- Statut : en vigueur, simplification assumée.

## R64 — Arrivée des ambulances (ferme Q27)
- Énoncé : probabilité γ par entrant ; injection à instant fixé pour la mesure.
- Statut : en vigueur.

## R65 — Côté SE
- Énoncé : parent seul écrivain (D26) et arbitre ; D19 = tableau de taille fixe ;
  2n processus de flux de piétons.
- Statut : en vigueur.

## R66 — Formulation de R46
- Énoncé : vitesse vers la moitié entrée permise seulement si la case suivante est libre
  et qu'aucun véhicule voisin n'y change de voie au même pas.
- Statut : en vigueur, à mesurer.

## Écarts entre le brief et ce que le rapport démontre (29/12)
- La proposition sur les invariants ne prouve pas que S \ F contient un trafic : énoncé à
  démontrer.
- (E1) et (E2b) par C3 : énoncé à démontrer.
- R66 ne couvre pas un changement de voie à un pas ultérieur (ambulance).
- « B = B_cyc » ne s'applique pas aux vagues de piétons (deux cellules demandées).
- « Depuis B un cycle apparaît » suppose une propriété de progrès et aucune ambulance.
- « Dépassements » sur les branches écarté : R42 limite le changement à la cession.

## Brief n° 2 du 29/12 (lots 1 et 2, décisions validées par Vianney)

## R67 — Deux couches
- Énoncé : un témoin sans protection, puis des mécanismes correctifs activables un à un,
  chacun rattaché à un problème classique de SE. Statut : en vigueur.

## R68 — Transitions du giratoire
- Énoncé : entrée fluide ; priorité à l'anneau en premier interrupteur ; rabattement sur le
  dernier tronçon, sinon un tour de plus ; sortie selon R25 ; flux piétons croisables ;
  au témoin, priorité droite à l'entrée et priorité aux piétons à l'engagement.
- Statut : en vigueur. Ajout de Claude à valider : au témoin, les cellules prises par
  l'entrant comptent comme occupées pour l'anneau.

## R69 — Résultats sur l'interblocage
- Énoncé : cycle pur sur la voie extérieure (K1 = N et aucun véhicule à sa sortie) ;
  atteignabilité du blocage à 2δ+3 ; minimalité ; l'ordre total ne s'applique pas.
- Statut : en vigueur. Formulation corrigée par la vérification (voir écarts).

## R70 — Politique garantie (G1, G2)
- Énoncé : pas de vague S→E sans moitié E libre ; pas d'admission laissant la voie
  extérieure pleine sans porte de sortie. Démontré sans ambulance ; suffisant, non exact.
  Variante K ≤ N−1 en comparaison. Statut : en vigueur.

## R71 — Politique tolérante (ε, H)
- Énoncé : G2 conservé, G1 relâché par un indicateur de risque (1 ou p^H). Statut : en vigueur.

## R72 — Anti-famine
- Énoncé : quota M_p au passage ; alternance et jeton M_e à l'entrée ; compteur ℓ_max sur
  la voie intérieure. Statut : en vigueur. À valider : la retenue de l'anneau par le jeton
  est un nouvel événement contrôlé (C4) ; M_p vide la première moitié du flux (et non
  seulement la moitié E).

## R73 — Observation
- Énoncé : parent producteur, affichage consommateur, tampon borné, producteur non bloquant.
  Côté code (brief) : `obsbus.c`, non vérifié depuis le rapport. Statut : en vigueur.

## Écarts entre le brief n° 2 et ce que le rapport démontre
- « Cycle pur ssi voie pleine » est faux en mode attente si un véhicule est à sa propre
  sortie occupée : condition ajoutée.
- La preuve d'atteignabilité ne tient pas pour v_max ≥ 2 (un aléa n'arrête pas un véhicule
  lancé) : démontré pour v_max = 1, énoncé à démontrer au-delà.
- E2b n'est démontré que pour le rabattement (ℓ_max) ; quota et jeton : à démontrer.
- L'exclusion dans les transitions du giratoire reste à démontrer.
- En plus du brief : preuve que G1 + G2 excluent l'interblocage (ensemble I), qui
  démontre l'énoncé sur l'invariant.
- Source ajoutée : `dijkstra-ewd623` (banquier).

## Brief n° 3 du 29/12 (lots 3 et 4, décisions validées par Vianney)

## R74 — Entrées
- Arrivées de Bernoulli par branche ; destinations par matrice D (uniforme en référence,
  pas de demi-tour) ; file selon R23. Ferme Q11. Statut : en vigueur.

## R75 — Modèle macroscopique
- Conservation, charge des tronçons, plafonds. Ajout : plafond q ≤ v_max/(v_max+1)
  démontré sur une voie fermée ; au passage, 1−φ est une borne et (1−φ)q_max une
  estimation. Statut : en vigueur.

## R76 — Réseau de Petri
- Places complémentaires, deux siphons, places de contrôle. Statut : en vigueur.

## R77 — Paramètres de référence (ferme D5, Q4)
- Δx = 7,5 m, Δt = 1 s, v_max = 5, n = 4, N = 40, L_e = L_s = 20, δ = 1, p = 0,2,
  τ_p = 3, Q_p = 20, M_p = 5, M_e = 10, ℓ_max = 1, H = 3, γ = 0,02, 500 + 5000 pas,
  30 graines. S2 à S4 à γ = 0 (garantie démontrée sans ambulance). Statut : en vigueur.

## R78 — Trois vérifications préalables (ferme Q2, Q3)
- Bouchon 5/6, entrée 0,5, barrière. Q3 : aucune comparaison à des données de terrain,
  écrit comme limite. Statut : en vigueur.

## R79 — Scénarios S1 à S6, interrupteurs coupés puis enclenchés. Statut : en vigueur.

## R80 — Commandes en direct, réinitialisation, exclusion mutuelle et ambulances au giratoire (tâches 11–13)
- Date : 2026-12-31
- Énoncé :
  - `CMD_RESET` (tâche 12) : sur demande du consommateur, le parent arrête et attend tous les processus véhicules et piétons, remet l'état à `t = 0` en conservant les réglages en vigueur, puis recrée les processus sans fermer le bus d'observation, le tube de commande ni le fichier `.obs`.
  - Exclusion mutuelle `--garantie` / `--tolerante` (R70, R71) : en ligne de commande comme dans `cmd_apply`, `garantie` (G1 strict) et `tolerante` ne peuvent pas être actives simultanément ; activer l'une coupe l'autre.
  - Ambulances au giratoire (tâche 13, R50, R64) : en CLI, `γ = 0` reste la valeur par défaut sur `--giratoire` (non-régression S1–S6). Si `γ > 0` ou sur injection, `VEH_CLASS_AMBULANCE` circule sur les branches et l'anneau ; si `priorite_ambulance == 1`, les véhicules devant elle tentent de céder vers la cellule adjacente libre.
  - Nouvelles commandes `cmdbus` (tâche 13) : `CMD_SET_GAMMA` (borné à `[0.0, 0.25]`), `CMD_SET_PRIO_AMB` (`0`/`1`), `CMD_INJECT_AMB` (injection d'une ambulance à la prochaine entrée libre, sur giratoire et route à 2 voies).
  - Observations (`OBS_VERSION = 6`, en-tête de 272 octets) : ajout de `amb_arrivals`, `amb_exits`, `amb_avg_time`, `amb_active`, `amb_blocked` et utilisation du drapeau `OBS_VEH_YIELDING` (`yielding`) pour les véhicules qui cèdent le passage.
- Statut : en vigueur (Vianney, tâche 13 étape 1).

## Écarts entre le brief n° 3 et ce que le rapport démontre
- Siphon de l'anneau : vrai seulement sans les transitions de sortie.
- Siphon de la branche : les cinq places libres ne suffisent pas, il faut ajouter les
  places d'occupation vides.
- Réseau ordinaire : un réseau coloré à couleurs finies se déplie ; la limite porte sur
  le réseau sans destinations.
- v_max = 5 donne 135 km/h : écrit comme non réaliste pour un giratoire.
- Valeurs de α et β non fixées : variables balayées.
- Chapitre 7 : section « Résultats » à remplir avec les CSV.
- Philosophes (idées d'une autre conversation) : non intégrées, contenu non reçu.

## Pour le suivi des tâches : ordre d'implémentation (28/12)
Six étapes, chacune testée avant la suivante : (1) état et grille à deux voies sans
changement ; (2) ambulance seule ; (3) demande de céder et rangement ; (4) conflit sur la
case voisine ; (5) retour ; (6) temps de parcours de l'ambulance, comparé à une route vide
et à une route sans priorité, selon la densité et p.

## Points à trancher

| ID | Question | Options | Où |
|----|----------|---------|----|
| Q1 | Préfixe des décisions du rapport | `R` séparé ; ou suite de `D` (D18…) | R3 |
| Q2 | Quel modèle doit être validé ? Les décisions en vigueur (D4, D6, D7, D12) définissent le modèle de Nagel-Schreckenberg ; les critères de Vianney visent un modèle qui fait mieux que lui | (a) valider NaSch et documenter ses limites ; (b) construire un modèle propre qui lève certaines limites, NaSch servant de témoin | criteres_validation.md §6 |
| Q3 | Référence empirique pour un giratoire | données d'autoroute (Neubert, Knospe) ; travaux sur giratoires (Fouladvand, Vasconcelos) ; les deux | criteres_validation.md §6 |
| Q4 | Valeurs de Δx et Δt | à fixer ; elles conditionnent la conversion de tous les critères en unités physiques | notations |
| Q5 | ~~`n` : branches ou voies de l'anneau~~ | tranché : R9 | — |
| Q9 | ~~Relâcher D9 aux sorties du giratoire~~ | tranché : R15 | — |
| Q10 | ~~Valeur de p~~ | tranché : R16 | — |
| Q11 | Garder Bernoulli ou passer à un équivalent discret de la loi M3 pour les débits élevés | — | main.tex §3.6 |
| Q12 | ~~Absence de famine~~ | tranché : R17 | — |
| Q13 | ~~Priorité entre piétons et véhicules au passage~~ | tranché : R29 | — |
| Q14 | ~~Valider H10, H11, sortie avant entrée, δ = 1~~ | tranché : R22–R25 | — |
| Q15 | ~~Règle de changement de voie sur l'anneau~~ | tranché : R22–R25 | — |
| Q16 | ~~Règle d'entrée (l'entrant cède le passage) : créneau exigé~~ | tranché : R22–R25 | — |
| Q17 | ~~Règle de sortie quand la sortie est occupée~~ | tranché : R22–R25 | — |
| Q18 | ~~Version garantie : « certain » contre quoi ?~~ | tranché : R45 | — |
| Q26 | Route à deux voies : deux voies de même sens ; portée r = v_max ; demande latérale acceptée si case libre et aucune ambulance dans les v_max cases derrière ; changement de voie occupant un pas | proposé | rapport §4.9 |
| Q27 | ~~Ambulance : loi d'arrivée~~ | tranché : R51, R64 | — |
| Q28 | ~~Véhicule rangé~~ | tranché : R56 | — |
| Q29 | ~~« Pas d'aléa »~~ | tranché : R55 | — |
| Q30 | ~~Raccordement à l'anneau~~ | tranché : R60 | — |
| Q31 | ~~File droite contre file gauche~~ | tranché : R68, R72 | — |
| Q32 | ~~Ensemble invariant avec trafic~~ | tranché : R70 (démontré) | rapport §6.7 |
| Q33 | Règle C3 : sûreté acquise (G1) ; absence de famine (quota M_p) à démontrer | ouvert en partie | rapport §6.7 |
| Q34 | ~~Véhicule ou vague au même pas~~ | tranché : R68 | — |
| Q19 | ~~Calcul local des états interdits~~ | tranché : R70 (test suffisant) | — |
| Q20 | ~~Horizon de la version tolérante~~ | tranché : R71 | — |
| Q21 | ~~Anneau entièrement plein~~ | tranché : R70 | — |
| Q37 | Intégrer les idées sur les philosophes | en attente du texte de Vianney | rapport §6 |
| Q35 | Témoin : départage entrant / anneau sur (·, a_k) | proposé | rapport §5.4 |
| Q36 | Jeton M_e : événement C4 ; quota M_p sur les deux moitiés | proposé | rapport §6.7 |
| Q22 | ~~Règle candidate au passage piéton~~ | tranché : R46 | — |
| Q23 | Ambulance : la règle 3 suffit-elle ; portée de l'héritage ; anneau plein ; entrée ; véhicule qui ne peut pas s'écarter | ouvert | section à rédiger |
| Q24 | ~~Famine et véhicule qui tourne sans sortir~~ | tranché : R72 | — |
| Q25 | Passage branche → anneau comme déplacement du pas synchrone (évite le plafond 0,5) | proposé | rapport §4.6 |
| Q6 | Lecture de D15 : l'exclusion comme condition d'admissibilité des états, l'absence de collision comme invariance par les règles | accepter ; reformuler | main.tex, ch. 3, postulat P1 |
| Q7 | Origine de chaque hypothèse H1–H9 (observation, source, simplification) | voir annexe C | main.tex, annexe C |
| Q8 | Libellés exacts de D1–D17 et de D11 (rejetée) | à reprendre de `journal.md` | main.tex, annexe B |

## Corrections apportées aux documents de travail

| Date | Document | Correction | Source |
|------|----------|------------|--------|
| 2026-12-11 | critères de Vianney, P(t_h) | NaSch ne produit aucun temps intervéhiculaire inférieur à un pas de temps ; le défaut est l'inverse de celui écrit | Knospe et al. 2004, §V.A ; Knospe et al. 2000 |
| 2026-12-11 | critères de Vianney, cc(ρ, j) | cc ≈ 1 en écoulement libre et dans les bouchons, ≈ 0 en synchronisé : cc sépare le synchronisé du reste, pas trois phases à lui seul | Neubert et al. 1999, Fig. 11 ; Knospe et al. 2004, §II.A |
| 2026-12-11 | critères de Vianney, filtres | les trois qualités d'Appert et Santen sont : simple à appliquer, discriminant, reconnu par la communauté ; la non-tautologie est un ajout | Appert, Santen 2001, §2.3 |
| 2026-12-11 | docs/sources.md, `appert-santen` | titre : « Modélisation du trafic routier par des automates cellulaires » ; en-tête : « Modélisation du trafic – Actes du groupe de travail 2001 » | acproc3.pdf |

## Sources vérifiées dans cette conversation

Voir `references.bib`. Ajoutées par rapport à `docs/sources.md` : `neubert1999`,
`knospe2000`, `knospe2002`, `knospe2004`, `lee2004`. Les autres entrées de
`docs/sources.md` seront revérifiées au moment de leur première citation.

Ajoutées le 28/12 : `grinstead-snell` (§11.2, absorption), `games-on-graphs` (§2.1,
attracteur), `ramadge-wonham1989` (§IV, événements contrôlables), `sha1990` (§II,
§III : inversion et héritage de priorité).
