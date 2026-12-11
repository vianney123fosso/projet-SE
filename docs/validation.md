# Validation

D5 est ouverte : rien ici n'est retenu. Ce fichier rassemble les critères candidats pour
la discussion, puis recevra les critères choisis et leurs résultats.

Règle une fois D5 tranchée : un critère est écrit ici **avant** de lancer la simulation
qui le teste, avec ce qu'on compare, à quoi, et avec quelle tolérance.

Exigences de départ (D5) : non-tautologie, pouvoir de discrimination, base empirique.

## Proposition de la revue du 11/12 : trois niveaux

- **V1, validité du modèle** : le modèle reproduit-il ce qu'il prétend reproduire ?
- **V2, correction de l'implémentation concurrente** : le programme multiprocessus
  calcule-t-il exactement le modèle décrit ?
- **V3, performance** : que coûte la solution SE ?

## Critères candidats

| ID | Niveau | Critère | Référence | Remarque |
|----|--------|---------|-----------|----------|
| C1 | V1 | Anneau, `p = 0` : débit stationnaire `J = min(vmax·ρ, 1 − ρ)` | résultat classique, source précise à vérifier | demande un mode anneau |
| C2 | V1 | Anneau, `vmax = 1`, mise à jour parallèle : diagramme fondamental exact | Schreckenberg et al. (arXiv:cond-mat/9412045), formule à recopier depuis l'article | demande un mode anneau |
| C3 | V1 | Bouchons spontanés pour `p > 0` (diagramme espace-temps) | Nagel, Schreckenberg 1992 | qualitatif |
| C4 | V1 | Vitesse de remontée des bouchons | chiffres de acproc3 à vérifier | D11 abandonnée : redevient candidat |
| C5 | V2 | Jamais deux véhicules dans une cellule | invariant | déjà vérifié par `assert` |
| C6 | V2 | Aucun processus zombie en fin de simulation | `waitpid` | phase processus |
| C7 | V2 | Même graine → mêmes trajectoires que la version séquentielle | comparaison des traces | demande un générateur par véhicule |
| C8 | V3 | Temps par pas selon le nombre de véhicules | mesure | phase processus |

## Critères retenus

Aucun pour l'instant.
