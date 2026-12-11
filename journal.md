# Journal de bord — projet SE, simulation d'un giratoire

Reprise à zéro, 2026-12-06. Une entrée par décision, rien n'est figé tant que Vianney ne l'a pas validé.

Une décision validée ne se réécrit pas : une nouvelle décision la remplace, et l'ancienne passe au statut « remplacée par Dxx » ou « abandonnée ».

## Cadre
- Livrables : rapport (prioritaire) et code.
- Les modèles sont construits par nous, chaque choix est documenté et justifié.
- Mathématiques en `n` voies, graphes et simulations avec `n = 4`.
- Départ : route simple à une voie ; deux voies une fois les éléments de base terminés (D17), puis extension progressive.
- Le giratoire est circulaire ; pour l'instant on ne traite que la route.

## Décisions
| N° | Décision | Date | Justification | Statut |
|---|---|---|---|---|
| D1 | La route est un espace discret de cellules de taille fixe, linéaire, non circulaire | 06/12 | choix de Vianney | en vigueur |
| D2 | Le véhicule est un point caractérisé par position, vitesse, accélération et destination ; on ajoutera des paramètres si le besoin se fait sentir | 06/12 | choix de Vianney | remplacée par D14 |
| D3 | Règles primaires : (1) pas de collision, deux véhicules ne sont jamais dans la même cellule au même instant ; (2) vitesse et accélération bornées, il existe une vitesse maximale | 06/12 | choix de Vianney | remplacée par D15 |
| D4 | Ordre de calcul de Nagel-Schreckenberg : accélération, décélération (sécurité), facteur aléatoire, nouvelle position | 06/12 | choix de Vianney ; justification de l'ordre à écrire nous-mêmes | en vigueur |
| D5 | Critères de validation : à définir à partir de la discussion en annexe (non-tautologie, discrimination, empirique) | 06/12 | à détailler | ouverte, en discussion |
| D6 | Accélération fixée à 1 cellule par pas pour l'instant | 06/12 | choix de Vianney | en vigueur |
| D7 | Décélération non bornée : freinage libre comme dans NaSch | 06/12 | choix de Vianney. Limite à garder : un véhicule peut passer de `vmax` à 0 en un pas, ce que la réalité ne permet pas | en vigueur |
| D8 | Un véhicule ne saute plusieurs cellules que si toutes sont libres | 06/12 | choix de Vianney. À préciser : libres à quel instant (voir D13) | remplacée par D16 |
| D9 | Route ouverte : une entrée et une sortie, le nombre de véhicules n'est pas constant | 06/12 | choix de Vianney | en vigueur |
| D10 | Arrivées : modèle statistique réaliste (probablement Poisson), à choisir plus tard. Destination de chaque véhicule : modèle statistique, à choisir plus tard | 06/12 | choix de Vianney | en vigueur |
| D11 | Test de la vitesse de remontée des bouchons écarté pour l'instant : il ne mesure pas directement la performance de la simulation côté SE. Il reviendra seulement s'il devient nécessaire | 06/12 | choix de Vianney | abandonnée le 11/12 ; le test redevient un critère possible, à discuter avec D5 |
| D12 | Départ : véhicules identiques, un véhicule par cellule, taille de cellule à fixer | 06/12 | choix de Vianney | en vigueur |
| D13 | Pour D8, « libres » s'entend à l'instant `t` (état figé, mise à jour synchrone comme NaSch) : un véhicule ne profite pas de la place que celui de devant libère au même pas | 06/12 | choix de Vianney. Limite à documenter : le temps de réaction est modélisé, mais le flux maximal est plus faible qu'avec une mise à jour séquentielle | en vigueur |
| D14 | Le véhicule a pour état sa position `x` et sa vitesse `v` ; sa longueur `l` (en cellules) est un paramètre ; l'accélération est un paramètre constant du modèle (D6), pas une variable d'état ; la destination est un champ différé, introduit quand elle servira (choix de sortie, de voie) | 11/12 | revue du 11/12 : distinguer état et paramètre ; cohérent avec le code de la tâche 1 | en vigueur |
| D15 | Règles primaires : (1) exclusion : une cellule contient au plus un véhicule à chaque instant (axiome) ; (2) la vitesse est bornée : `0 ≤ v ≤ vmax`. L'absence de collision n'est pas posée : c'est une propriété à démontrer à partir de l'exclusion et de la règle de décélération | 11/12 | revue du 11/12 : ne pas poser comme hypothèse ce qui se démontre | en vigueur |
| D16 | Un véhicule ne saute plusieurs cellules que si toutes sont libres à l'instant `t` (D13). Sur une voie unique sans dépassement, c'est une conséquence de la règle de décélération (à démontrer) ; la règle garde son rôle propre aux zones de conflit (insertions, passages piétons) | 11/12 | revue du 11/12 | en vigueur |
| D17 | Une seule voie tant que les éléments de base ne sont pas terminés ; deux voies ensuite | 11/12 | choix de Vianney ; lève la contradiction entre le cadre (« deux voies par sens ») et `SPEC.md` (« une voie, un sens ») | en vigueur |

## Évolutions envisagées (idée, rien de décidé)
- Route découpée en segments plus fins, véhicules occupant plusieurs cellules : déplacement plus lisse, véhicules de tailles différentes (processus plus ou moins gourmands en ressources).
- La longueur `l` du véhicule est déjà dans la règle de sécurité vue dans la discussion (`d − l`) : la garder comme paramètre, avec `l = 1` au départ.
- D'autres variables pourront changer.

## Idées pour la tâche 2 (08/12) — à discuter, non décidées
Notées pendant la préparation de la tâche 2. Ce sont des pistes, pas des décisions : leur rigueur reste à examiner.
- Le véhicule de devant est en fin de liste (choix d'implémentation plutôt que de modèle).
- Un véhicule sorti est inactif et n'est plus un obstacle.
- L'écart est la position du meneur moins celle du suiveur moins 1.
- Le premier véhicule n'a pas de meneur.
- Les véhicules partent de la première case.
- Instants d'entrée statistiques (Poisson) ; vitesses statistiques (loi normale envisagée). Remarque de la revue : la vitesse instantanée est un résultat du modèle ; ce qui pourrait être tiré au hasard est la vitesse maximale de chaque véhicule.

## Points à trancher
1. (réglé, voir D13)
2. Entrée et sortie : où et comment un véhicule entre sur la route, ce qui se passe si la cellule d'entrée est occupée, comment il sort.
3. Taille de cellule et durée d'un pas (à fixer).
4. Critères de validation à retenir (D5).
5. Destination : à partir de quand elle intervient (choix de sortie au giratoire, choix de voie), pas pour la route simple.

## Points soulevés par la revue du 11/12 (à discuter)
- Mise à jour synchrone et processus : des processus sont asynchrones ; réaliser D13 avec plusieurs processus demandera une barrière à chaque pas et un état à `t` lu par tous. À traiter au passage aux processus.
- Structure de l'état : liste ordonnée de véhicules ou grille de cellules. La liste ne survit pas aux insertions du giratoire ; la grille correspond à la ressource partagée côté SE.
- Générateur aléatoire par véhicule (graine dérivée de l'identifiant), pour que l'ordre d'exécution des processus ne change pas les tirages.
- Mode anneau périodique (densité conservée) pour comparer la simulation aux résultats connus.
- Arrivée quand la première case est occupée : rejet ou file d'attente (producteur/consommateur).

## Pour plus tard
- Lien SE : processus par véhicule, zones de conflit comme ressources, équité à l'entrée.
- Piétons.
- Vérifier les chiffres cités dans la discussion (15 à 18 km/h pour la remontée d'un bouchon, 0,2 s de temps intervéhiculaire minimum) dans acproc3 avant de les utiliser.

## Progression
- [x] Définitions de base (D1 à D4)
- [x] Accélération, décélération, saut de cellules (D6 à D8)
- [ ] Règle de mise à jour écrite proprement
- [ ] Entrée et sortie
- [ ] Critères de validation
- [x] Premier code : afficher une route et un véhicule (tâche 1, code terminé le 07/12 ; validation de Vianney à consigner)

## Séances
- 11/12 : passage d'opencode à Claude Code. Revue des décisions D1 à D13 : D2, D3, D8 reformulées (D14, D15, D16), D11 abandonnée, D17 ajoutée, D5 reste ouverte. Idées de la tâche 2 consignées comme pistes. Ajout de `docs/`, `rapport/`, `outils/` et de la configuration `.claude/`.
