# Consignes du prof

Ce fichier ne contient que ce que le prof a demandé. Les choix et interprétations vont
dans `journal.md`.

## Sujet

Simulation de trafic routier et piétonnier sur un giratoire multivoies, au croisement
perpendiculaire de deux routes bidirectionnelles.

## Contraintes techniques

- Langage : C/C++.
- Chaque véhicule et chaque flux de piétons est un processus.
- Chaque processus est créé par `fork` d'un processus parent appelé « simulation ».

## Livrables

- Un rapport et le code. Le rapport est prioritaire.
- Le code n'est pas prioritaire, mais le résultat visuel doit être visible à chaque étape.

## Ce que le rapport doit faire

1. Décrire les modèles mathématiques utilisés, le plus précisément possible.
2. Construire ces outils mathématiquement et physiquement.
3. Démontrer qu'ils peuvent servir à la simulation.
4. Montrer que la situation se ramène à un problème de systèmes d'exploitation,
   et proposer une solution en conséquence.

Les modèles doivent se chevaucher, se compléter et être compatibles entre eux.

## Généralité

Travail flexible, sans nombre figé : en mathématiques, `n` voies ; pour les graphes et
les simulations, `n = 4`.

## Informations manquantes

- À COMPLÉTER : date de rendu.
- À COMPLÉTER : travail individuel ou en groupe.
- À COMPLÉTER : longueur ou format imposé du rapport, soutenance éventuelle.
- À COMPLÉTER : `n` désigne-t-il les branches du giratoire ou les voies de l'anneau ?
