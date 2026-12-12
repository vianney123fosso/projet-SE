# Décisions à prendre (après la phase 3)

Rédigé par Claude le 11/12 pour Vianney. Chaque point explique la question, donne les
options et leurs conséquences, puis laisse une ligne « Réponse » à remplir. Les numéros R
renvoient à `RISQUES.md`.

Ordre conseillé : A, D (rapides) ; B ; C ; E et F ensemble ; G pour le rapport.

---

## A. Ligne de la phase 3 dans `SPEC.md` §10

**Question.** `SPEC.md` ne peut être modifié qu'avec ton accord. Il manque la ligne :
« Phase 3 : un processus par véhicule (`SPEC_phase3.md`) — terminée le 11/12 ».

**Conséquence.** Aucune sur le code ; `SPEC.md` reflète l'état réel du projet.

**Réponse :**

---

## B. Un processus véhicule meurt pendant la simulation (R3)

**Question.** À chaque pas, le parent attend que chaque véhicule lui dise « j'ai fini »
(sémaphore `done`). Si un véhicule meurt avant de le dire (bug qui déclenche une assertion,
`kill` manuel), le parent attend pour toujours : le programme se fige sans message.
Le cas inverse (le parent meurt) est déjà réglé par `prctl` (R18).

Exemple : 5 véhicules sur la route, le parent attend 5 « j'ai fini » ; le véhicule 3
plante ; le parent n'en reçoit que 4 et reste bloqué.

**Options.**
- **(a) Garder ainsi (actuel).** On considère que c'est un bug du code, pas une situation du
  modèle. Rien à ajouter. En cas de bug : programme figé, il faut l'arrêter à la main
  (Ctrl-C ne suffit pas, le parent est bloqué dans l'attente).
- **(b) Attente avec délai.** Le parent attend au plus quelques secondes, puis vérifie si un
  fils est mort et arrête tout proprement avec un message. Il faut choisir une durée, qui
  serait une valeur arbitraire ; un pas très lent (machine chargée) pourrait être pris à
  tort pour une panne.
- **(c) Signal `SIGCHLD`.** Le noyau prévient le parent dès qu'un fils meurt ; le parent
  interrompt son attente, constate la mort et s'arrête proprement. Diagnostic immédiat,
  sans durée arbitraire. Code plus délicat (un gestionnaire de signal de plus, à combiner
  avec Ctrl-C).

**Conséquences pour la suite.** (c) donne du contenu au chapitre SE (signaux, détection de
panne, processus zombies) et sera utile au giratoire, où les processus seront plus
nombreux. (a) suffit tant que le code n'a pas de bug.

**Recommandation de Claude :** (c).

**Réponse :**

---

## C. Définition du test de charge V13 (R19)

**Question.** V13 doit montrer que le système tient la charge (beaucoup de processus en même
temps, pas d'interblocage). Avec ses paramètres (L = 500, α = 1, p = 0,2), on n'atteint que
53 véhicules simultanés, car l'entrée laisse passer au plus un véhicule par pas et ils
traversent vite (voir E). Claude a ajouté un cas « route pleine au départ » (500 véhicules,
donc 500 processus d'un coup) dans `tests/test_proc.c` ; il passe.

**Options.**
- **Ajouter le cas « route pleine » à V13 dans `SPEC_phase3.md`.** Le critère de charge
  devient réel.
- **Laisser V13 tel quel.** Le test existe dans le code mais pas dans la spec.

**Réponse :**

---

## D. Renvois et nommage dans `SPEC_phase3.md` (R9, R10)

**Question.** La spec de la phase 3 renvoie à `SPEC_phase2.md` (devenu
`Tache_02_plusieurs_vehicules.md`), à `ecart` et `nouvelle_vitesse` (`gap` et
`new_velocity` dans le code), et dit « D27 sans objet » alors que D27 est maintenant le
tirage (option a de R14). Par ailleurs, « phase 3 » cohabite avec la « tâche 3 » de
`SPEC.md` (critères de validation).

**Options.**
- **Corriger la spec** (quelques lignes, aucun effet sur le code), et choisir un nommage :
  par exemple tâche 3 = processus, tâche 4 = critères de validation.
- **Laisser.** Risque de confusion pour le rapport ou un lecteur extérieur.

**Réponse :**

---

## E. L'entrée de la route sature (R36) — décision la plus lourde pour la suite

**Question.** Un véhicule entre à vitesse 0 (`v_inj = 0` par défaut) et occupe la case 0 au
moins un pas, souvent plus à cause du ralentissement aléatoire. L'entrée ne laisse donc pas
passer un véhicule à chaque pas. Au-delà d'environ α = 0,4, augmenter α n'ajoute plus de
véhicules sur la route : les arrivées s'accumulent dans la file puis sont perdues.

Exemple mesuré (L = 30, p = 0,3, 200 pas, graine 7) : 82 entrées pour α = 0,5 comme pour
α = 0,9 ; avec α = 0,9, 87 arrivées perdues.

Conséquence : une courbe « débit en fonction de α » mesurerait la capacité de l'entrée, pas
le comportement de la route.

**Options.**
- **(a) Étudier la capacité de l'entrée** en fonction de `v_inj` et `p`, et en faire un
  résultat du rapport. Utile ensuite pour les entrées du giratoire, qui auront le même
  problème.
- **(b) Mesurer la route sur un anneau fermé** (idée de la revue du 11/12) : nombre de
  véhicules fixe, densité contrôlée, comparaison possible avec les résultats connus de
  Nagel-Schreckenberg (diagramme fondamental). Demande une nouvelle décision (mode anneau)
  et un peu de code.
- **(c) Les deux.** Plus complet : (b) valide le modèle de route, (a) caractérise l'entrée.

**Recommandation de Claude :** (c), en commençant par (b), qui sert aussi à F.

**Réponse :**

---

## F. Critères de validation (D5, ouverte depuis le 06/12)

**Question.** Sans critères choisis, le rapport ne peut pas affirmer que le modèle est
valide. `docs/validation.md` contient des candidats (C1 à C8), dont plusieurs demandent le
mode anneau de E (b). Tu as modifié `docs/validation.md` récemment (non commité) : Claude ne
l'a pas relu en détail.

**Options.**
- **Trancher D5 maintenant**, à partir de `docs/validation.md`, avec E.
- **Après E**, une fois qu'on sait ce qu'on peut mesurer.

**Réponse :**

---

## G. Points du rapport (aucun effet sur le code)

| Point | Ce qu'il faut faire | Qui |
|---|---|---|
| R30 | Relire la preuve d'absence de collision (`SPEC.md` §5.4) et les hypothèses H-01 à H-03 | Vianney |
| R16 | Trouver la source des constantes du tirage (splitmix64 et les deux multiplicateurs) | Claude cherche, Vianney valide |
| R31 | Noter la page et l'équation des règles de Nagel-Schreckenberg (article de 1992) | lecture |
| R32 | Corriger la référence `barlovic1998` (mauvais numéro arXiv) | Claude, après vérification |
| R33 | Installer LaTeX (le rapport n'a jamais été compilé) | Vianney (installation) |
| R23 | Confirmer : une entrée sans emplacement libre est un `assert` (cas impossible) | Vianney |
| `prctl` | Mentionner dans le rapport que le code est propre à Linux | Claude, à la rédaction |

**Réponses :**

---

# Suite donnée aux réponses (11/12, Claude)

Tous les points A à G sont réalisés ; détail et commandes dans le bilan de la session.
`journal.md` n'a pas été modifié : voici le texte proposé, à copier ou à corriger.

## Lignes proposées pour le tableau des décisions

| D29 | Mode anneau (mesure) : positions modulo L pour l'écart et le déplacement ; N véhicules fixé, aucune arrivée ni entrée ; placement initial aléatoire (N cases tirées sans remise, tirage(graine, UINT64_MAX, k)), vitesse 0 ; T0 pas de mise en régime non écrits dans les fichiers ; passages comptés à la limite x = L → 0. Option `-A`, avec `-N` obligatoire et `-a`, `-i`, `-q` refusés | 11/12 | choix de Vianney (réponse E) : mesurer la route sans les effets de l'entrée (R36). Détails de codage choisis par Claude, à valider (RISQUES.md, R37) | proposée |
| D30 | Configurations de départ, communes à `./sim` et `./sim_proc` : vide (défaut en route ouverte), pleine, aléatoire (N), bouchon (N véhicules sur les cases 0 à N − 1), toutes à l'arrêt ; ids croissants de l'aval vers l'amont. Option `-c` | 11/12 | choix de Vianney (réponse C) : la version séquentielle doit charger la configuration de V13 « route pleine » ; et (réponse E) bouchon compact au départ | proposée |
| D31 | Panne d'un véhicule : le parent attend `fini` par `sem_timedwait` (tranches de 100 ms) ; à chaque tranche expirée, `waitpid(WNOHANG)` sur chaque véhicule. Panne = fils tué par un signal, ou code ≠ 0, ou fin alors qu'il est actif ; jamais une durée. Arrêt de tous les fils et code 1 | 11/12 | choix de Vianney (réponse B) : `SIGCHLD` n'est pas une panne et expose au réveil perdu | en vigueur |

## Ligne proposée pour « Séances »

- 11/12 (suite) : réponses de Vianney aux points A à G (`DECISIONS_A_PRENDRE.md`). `docs/validation.md` v2 commité. Spec de la phase 3 renommée `Tache_03_processus.md` (tâche 3 = processus, tâche 4 = critères de validation), renvois corrigés. Détection des pannes de véhicule (D31). Configurations de départ (D30) et mode anneau (D29, proposées) ; V13 « route pleine » identique entre `sim` et `sim_proc`. Sources du tirage vérifiées (Steele et al. 2014, Vigna, Stafford) ; C1, C2 choisies par Vianney. R36 corrigé ; capacité de l'entrée différente du débit de sortie d'un bouchon à p = 0 et p = 0.3 (R39).

## Ligne proposée pour « Progression »

- [x] Tâche 3 : décisions B et C du 11/12 (panne d'un véhicule, V13 route pleine)
- [ ] Mode anneau (D29) : code et tests faits, décision à valider

## Ce que le journal doit encore dire sur D27

Dans la colonne « Justification » de D27, remplacer « Sources des constantes : à compléter
(`RISQUES.md`, R16) » par : « Finaliseur : splitmix64 (`steele2014`, constantes vérifiées
dans `vigna2015splitmix` et `stafford2011`, Mix13). C1, C2 : choisies par Vianney, seule
propriété requise : impaires ».
