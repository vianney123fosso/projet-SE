A — Ligne de la phase 3 dans SPEC.md

Réponse proposée : oui. Utiliser le nom de fichier retenu en D (par exemple Tache_03_processus.md), pas SPEC_phase3.md.

B — Un véhicule meurt pendant la simulation

Je suis d'accord pour détecter la panne. Mais l'option (c), telle qu'elle est décrite, a deux défauts :

Un SIGCHLD n'est pas une panne. Chaque véhicule qui sort normalement en envoie un, donc il y en a presque à chaque pas. La panne se reconnaît au statut du fils donné par waitpid : tué par un signal, ou code de sortie ≠ 0, alors qu'il était encore actif.
Il y a une course : le réveil perdu. Si le signal arrive juste avant que le parent entre dans sem_wait, le gestionnaire a déjà tourné et le parent se bloque quand même. C'est le cas classique du réveil perdu.

Réponse proposée : (b) modifiée, sans délai de panne.

Le parent attend avec sem_timedwait par tranches de 100 ms.
À chaque tranche expirée, il appelle waitpid(pid, WNOHANG) sur chacun des véhicules qu'il attend.
Une panne se constate par le statut du fils, jamais par une durée : une machine lente ne déclenche pas de fausse panne, et la course disparaît.
Il faut aussi vérifier une chose dans le code : sur EINTR, la boucle d'attente doit tester l'indicateur de Ctrl-C avant de relancer l'attente. Si Ctrl-C ne débloque pas le parent, c'est probablement qu'elle relance sans tester.

Point lié à vérifier, R18 (prctl) : PR_SET_PDEATHSIG ne couvre pas le cas où le parent meurt avant l'appel à prctl. Le fils doit appeler getppid() juste après et se terminer s'il n'est plus fils du processus « simulation ».

C — Test de charge V13

Réponse proposée : ajouter le cas « route pleine » à V13. Critères :

l'exécution se termine ;
V1–V4 et V12 tiennent ;
même trace que la version séquentielle à partir de la même configuration de départ. Il faut pour cela que la phase 2 sache charger cette configuration, sinon V11 ne couvre pas ce cas.
D — Renvois et nommage

Réponse proposée : corriger la spec.

Garder la convention du dépôt : tâche 3 = processus, tâche 4 = critères de validation.
Utiliser les noms du code (gap, new_velocity).
Pour D27, c'est journal.md qui fait foi. S'il dit que D27 est le tirage, la spec doit le dire aussi, et ma mention « sans objet » est à retirer.
E — Saturation de l'entrée

Le constat de l'agent est juste. Sa cause ne l'est pas : la vitesse d'entrée n'y est pour rien. Mesures sur L = 30, T = 2000, graine 7 :

p	α	v_inj = 0	v_inj = 5
0,3	0,5 / 0,9 / 1	823 entrées	823 entrées
0	1	1001 entrées (0,50 par pas)	1003
0,5	1	618 entrées (0,31 par pas)	—

En regardant pas à pas, avec v_inj = 5 et p = 0 :

les véhicules entrent vite, mais les écarts derrière l'entrée se réduisent à chaque nouvelle entrée ;
au bout de six pas, une file à l'arrêt s'est formée devant la case 0 ;
à partir de là, l'entrée ne débite plus que ce qui sort de cette file : un véhicule tous les deux pas à p = 0.

C'est la mise à jour synchrone qui fixe cette limite : un véhicule arrêté ne peut pas avancer dans la case que son meneur libère au même pas.

Conséquences :

l'option (a), « capacité en fonction de v_inj et p », n'a de sens qu'en fonction de p : à saturation, v_inj ne joue pas ;
la capacité de l'entrée est en fait le débit de sortie d'une file à l'arrêt. C'est exactement la grandeur du critère C-f (débit de sortie des bouchons) de criteres_validation.md. Le même phénomène se produira aux entrées du giratoire.

Réponse proposée : (c), en commençant par (b), le mode anneau. Il faudra une décision pour définir ce mode :

position x mod L ;
N véhicules fixé, aucune arrivée ;
placement initial aléatoire, vitesse 0 ;
un nombre de pas de mise en régime, non mesurés.

Sur l'anneau, on mesure le diagramme fondamental, et aussi le débit de sortie d'un bouchon (bouchon compact au départ). Le constat corrigé sur l'entrée est à consigner dans RISQUES.md (R36).

F — Critères de validation (D5)

Réponse proposée : après E (b). On saura alors ce qu'on peut mesurer. D5 se tranche dans la conversation du rapport, à partir de criteres_validation.md v2 et de ton docs/validation.md. Commite-le d'abord, pour que l'agent et moi lisions la même version.

G — Points du rapport
R16 — sources du tirage.
SplitMix est décrit par l'article de Steele, Lea et Flood aux actes d'OOPSLA '14 (ACM, p. 453-472, DOI 10.1145/2660193.2660195). La constante d'incrément 0x9e3779b97f4a7c15 y est la « gamma » dorée.
hackage.haskell.org
hackage-origin.haskell.org
Les deux constantes du mélange viennent d'une variante due à David Stafford : l'article LXM étudie comme fonctions de mélange le finaliseur de MurmurHash3 et des variantes de Stafford, Lea et degski. La valeur exacte est à vérifier dans le code de référence splitmix64.c de Vigna avant de la citer.
di.unimi.it
Les deux multiplicateurs C1 et C2 : c'est moi qui les ai choisis. Il n'y a pas de source à chercher, et ils ne demandent qu'une propriété : être impairs, donc inversibles modulo 2⁶⁴. Le rapport doit le dire tel quel.
R23 : confirmer l'assert. Le cas est impossible : une entrée exige la case 0 libre, donc au plus L − 1 véhicules sont actifs, et il reste toujours un emplacement libre. En phase 3, l'emplacement est récupéré par waitpid (étape 3) avant l'entrée (étape 6).
R33 : si l'installation de LaTeX bloque, Overleaf compile le rapport sans rien installer. Le rapport est déjà découpé pour Overleaf.
R30, R31, R32, prctl : rien à ajouter. R32 se règle dans la conversation du rapport.
