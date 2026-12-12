# Interface graphique — toutes les options, analysées

> Document de travail du 12/12, conservé pour la traçabilité. Les décisions retenues sont D33 à D40 (`journal.md`) et la spec `phase1_Route_et_Vehicules/Tache_05_interface.md` ; elles priment en cas d'écart. Correction du 12/12 : le passage de `man 2 fork` cité est dans la section DESCRIPTION, pas NOTES ; il ne parle pas de bibliothèques graphiques. Le fait qu'une bibliothèque graphique crée des threads est à mesurer en G0.

Version du 12/12. Complète `docs/brief_interface.md` (version 2) : les principes de son §3 valent pour toutes les options ci-dessous. Rien n'est décidé.

## 0. Ton idée, reformulée

Un **processus de visualisation** distinct, qui dispose d'une **ressource « observable »** : à chaque pas, le parent y dépose tout ce qu'il faut afficher, et le processus de visualisation la lit pour dessiner en direct. Ce processus pourrait lui-même créer des threads.

C'est bien l'idée. Elle laisse ouvertes quatre questions indépendantes :
1. **Où vit la fenêtre** : quel processus dessine.
2. **Ce qu'est concrètement la ressource « observable »** : tube, mémoire partagée, file de messages, fichier.
3. **Le rapport de temps** entre simulation et affichage : chaque pas montré, dernier état seulement, ou relecture.
4. **La bibliothèque graphique.**

Chaque question a plusieurs réponses. On les analyse une par une, puis on regarde les combinaisons cohérentes (§5) et les performances mesurées (§6).

## 1. Où vit la fenêtre

| Option | Description | Pour | Contre | Verdict |
|---|---|---|---|---|
| **1.1** Dans le parent | le processus « simulation » ouvre la fenêtre et dessine | un seul programme ; accès direct à l'état | le parent fait `fork` à chaque entrée de véhicule ; une bibliothèque graphique peut créer des threads (à mesurer en G0) ; après `fork` dans un programme à plusieurs threads, le fils n'a droit qu'aux fonctions sûres vis-à-vis des signaux (`man 2 fork`, DESCRIPTION), et nos véhicules appellent `sem_wait` | exclu tel quel |
| **1.1 bis** Dans le parent, véhicules lancés par `fork` + `exec` | chaque véhicule devient un exécutable séparé ; après `exec`, le fils est un processus neuf, donc le parent peut avoir des threads | lève l'interdiction de 1.1 | change D23 et D24 : segment nommé (`shm_open`), sémaphores à rouvrir dans chaque véhicule ; un `exec` à chaque entrée ; refonte du cœur validé (`proc.c`) | possible, mais c'est le cœur du projet qu'on modifie pour l'interface |
| **1.2** Thread d'affichage dans le parent | le parent crée un thread qui dessine | accès direct à l'état | même problème que 1.1 : le parent devient multithread et continue de faire `fork` | exclu |
| **1.3** Processus d'affichage forké, sans `exec` | le parent crée un fils dédié ; ce fils initialise la fenêtre après le `fork` et ne fait jamais `fork` lui-même | sûr ; hérite du segment partagé (D24) sans `shm_open` ; un seul exécutable | hérite aussi de tout l'état du parent (fichiers ouverts, tampons : `fflush` avant) ; partage la mémoire de la simulation (un bug d'affichage peut la corrompre, sauf `mprotect` en lecture seule) | bon candidat |
| **1.4** Exécutable séparé lancé par `fork` + `exec` | le parent lance `visu` | processus neuf, aucun héritage ; `visu` peut aussi rejouer un fichier seul ; un plantage de `visu` n'atteint pas la simulation | deux exécutables ; la ressource doit être transmise explicitement (descripteurs de tube, ou segment nommé) | bon candidat |
| **1.5** Programme lancé à part par l'utilisateur | `./sim_proc ... \| ./visu`, ou tube nommé | aucun code de lancement dans le parent | moins intégré : la simulation ne sait pas qu'elle est regardée ; pas de commandes en retour sans canal en plus | utile en complément (relecture), pas comme solution principale |

**Les threads dans le processus de visualisation (ton idée).** Ils sont possibles en 1.3, 1.4 et 1.5, puisque ce processus ne fait jamais `fork`.
- **Découpage habituel :**
  - un thread lecteur reçoit et décode les observations, puis les range dans une file protégée par un mutex ;
  - le thread principal garde la fenêtre, le dessin et les événements. Avec raylib et OpenGL, le dessin doit rester sur le thread qui a créé la fenêtre.
- **Gain :** une fenêtre toujours réactive, même si les données arrivent par à-coups.
- **Coût :** une file partagée et sa synchronisation.
- **Avis franc : inutile au départ.** Un seul thread qui consulte la ressource sans bloquer à chaque image (`poll` sur un tube, ou lecture d'un index en mémoire partagée) suffit largement (§6). Les threads se justifieront si un calcul lourd s'ajoute à l'affichage, par exemple des statistiques en direct sur de longues fenêtres.

## 2. Ce qu'est la ressource « observable »

À chaque pas, le parent produit une observation : véhicules, compteurs, plus tard ressources et attentes. Il faut la faire passer au processus de visualisation.

| Option | Fonctionnement | Livraison | Blocage du parent | Coût mesuré | Contenu SE |
|---|---|---|---|---|---|
| **2.1** Tube (`pipe`) | le parent écrit une observation sérialisée, la visualisation la lit | chaque pas, dans l'ordre | quand le tampon du noyau est plein (64 Kio par défaut) | 2,3 µs par observation de 6 Kio | tube, producteur-consommateur géré par le noyau, `SIGPIPE` |
| **2.2** Mémoire partagée, un emplacement, deux sémaphores | le parent copie l'observation dans le segment, poste `plein` ; la visualisation copie, poste `vide` | chaque pas | à chaque pas, tant que la visualisation n'a pas copié | 26 µs par observation (un aller-retour de changement de contexte) | producteur-consommateur à une place, programmé par nous |
| **2.3** Mémoire partagée, tampon circulaire de K emplacements | producteur-consommateur borné classique (sémaphores `vides` et `pleins`) | chaque pas | seulement avec K pas d'avance | entre 2.1 et 2.2 (les sémaphores ne bloquent plus à chaque pas) | le problème du tampon borné, écrit à la main |
| **2.4** Mémoire partagée, triple tampon « dernier état », sans verrou | le parent écrit dans un tampon libre puis publie son indice par une opération atomique (C11 `stdatomic.h`) ; la visualisation prend le plus récent | **dernier état seulement** : des pas sont sautés | jamais | une copie, environ 0,05 µs | synchronisation sans verrou ; plus délicate à démontrer correcte ; il faut vérifier que l'atomique est sans verrou entre processus (`atomic_is_lock_free`) |
| **2.5** Lecture directe du segment de la simulation | la visualisation lit `Shared` tel quel ; le pas reçoit une troisième phase de barrière pour qu'elle lise au bon moment | chaque pas | à chaque pas | le plus faible en théorie | une phase de barrière de plus |
| **2.6** File de messages POSIX ou socket local | comme le tube, avec des frontières de messages | chaque pas | file pleine | proche du tube | files de messages ; mais un message est limité à 8 192 octets par défaut sous Linux (`/proc/sys/fs/mqueue/msgsize_max`), ce que l'observation du giratoire pourra dépasser |
| **2.7** Fichier | enregistrer, puis rejouer | après coup | non | écriture séquentielle | aucun |

**Avis franc :**
- **2.5 est à écarter.** C'est la plus rapide sur le papier, mais l'affichage dépendrait de la structure interne de la simulation : toute évolution de `State` le casserait. Et c'est l'affichage qui imposerait la troisième phase de la barrière.
- **2.6 n'apporte rien de plus que le tube**, avec une limite de taille en plus.
- **2.7 n'est pas du direct,** mais c'est un complément utile à toutes les autres : relecture, retour en arrière, démonstration sans relancer.
- **Les vrais candidats sont 2.1, 2.3 et 2.4.** Ils diffèrent par leur sémantique (chaque pas, ou dernier état) bien plus que par leurs performances.

## 3. Rapport de temps entre simulation et affichage

| Mode | Ce qu'on voit | La simulation | Transports qui le permettent |
|---|---|---|---|
| **3.1** Pas à pas synchronisé | chaque pas, sans en sauter | va au rythme de l'affichage (contre-pression ou attente) | 2.1, 2.2, 2.3 |
| **3.2** Libre | le dernier état disponible | tourne à pleine vitesse | 2.4 ; 2.1 et 2.3 si l'affichage lit tout et ne dessine que le dernier |
| **3.3** Différé | tout, avec retour en arrière | indépendante | 2.7 |

On voudra probablement les trois : 3.1 pour regarder et faire du pas à pas, 3.2 pour une longue simulation, 3.3 pour revenir en arrière et faire une démonstration. **Le tube (2.1) et le tampon circulaire (2.3) couvrent 3.1 et 3.2.** Le triple tampon (2.4) ne couvre que 3.2, sauf à ajouter un mécanisme de pas à pas.

## 4. Bibliothèque graphique

| Bibliothèque | Langage | Pour | Contre |
|---|---|---|---|
| **raylib** (+ raygui) | C | API minimale ; dessin 2D et texte immédiats ; raygui fournit boutons et curseurs | accents : charger une police TTF avec ses points de code ; paquet présent dans les versions récentes de Debian/Ubuntu, à vérifier sur ta version, sinon sources dans le dépôt |
| **SDL2** (+ SDL_ttf) | C | très répandue, paquets partout | plus bas niveau : pas de boutons, tout à écrire |
| **GTK 4** | C | vraies fenêtres, menus, formulaires | lourde, verbeuse, modèle à événements plus long à apprendre ; dessin par Cairo |
| **Dear ImGui** (+ ImPlot) | C++ | panneaux, curseurs et courbes en direct presque gratuits ; très utilisée pour les outils de simulation | C++ ; sources à intégrer ; demande un moteur de rendu (SDL2 ou GLFW) |
| **Qt** | C++ | très complète | lourde : outils propres (`moc`), dépendance importante ; disproportionnée ici |
| **Xlib** | C | aucune dépendance au-delà de X11 | très bas niveau ; pas native sous Wayland |
| **ncurses** | C | aucune fenêtre ; fonctionne partout | texte seulement : pas une interface graphique au sens de la consigne |

**Avis franc :** raylib ou Dear ImGui. raylib si tu veux rester en C avec une API courte. Dear ImGui si tu veux des panneaux et des courbes riches sans les dessiner, au prix du C++ dans l'affichage. Un essai d'une demi-heure de chacune départagera mieux qu'une analyse.

## 5. Les combinaisons cohérentes

| Combinaison | Résumé | Forces | Faiblesses |
|---|---|---|---|
| **C1** = 1.4 + 2.1 (+ 2.7) | `visu` séparé, lancé par `fork` + `exec`, relié par un tube ; même format pour les fichiers | la plus robuste et la plus découplée ; relecture gratuite ; un plantage de `visu` ne touche pas la simulation | la partie « interface » apporte peu de contenu SE propre (tube et `exec` seulement) |
| **C2** = 1.3 + 2.3 (+ 2.7) | processus d'affichage forké ; ressource observable = tampon circulaire en mémoire partagée, sémaphores `vides`/`pleins` | c'est exactement ton idée de ressource observable ; producteur-consommateur borné écrit par nous, à démontrer dans le rapport ; chaque pas livré | la visualisation partage la mémoire de la simulation (protéger en lecture seule) ; enregistrement à écrire à part ; un bug de synchronisation peut bloquer la simulation |
| **C3** = 1.3 + 2.4 | processus d'affichage forké, dernier état par triple tampon sans verrou | le parent ne bloque jamais ; idéal pour regarder une longue simulation | pas de pas à pas sans mécanisme en plus ; synchronisation sans verrou difficile à démontrer ; pas de relecture |
| **C4** = 1.1 bis | fenêtre dans le parent, véhicules lancés par `fork` + `exec` | un seul programme d'affichage, accès direct | refonte du cœur validé (D23, D24, `proc.c`) pour une raison d'interface ; un `exec` à chaque entrée |

**Mon classement, franchement.**
1. **C1 si la priorité est la robustesse** et la vitesse de réalisation.
2. **C2 si tu veux que l'interface serve aussi le chapitre SE.** Une ressource partagée avec un producteur (le parent) et un consommateur (l'affichage), synchronisée par nous. Plus tard, avec plusieurs lecteurs (affichage, enregistrement, statistiques), ce sera un problème de lecteurs-rédacteurs. C'est plus de travail et plus de risque, mais c'est cohérent avec le sujet.
3. **C3** seulement comme mode « pleine vitesse » ajouté à C2 plus tard.
4. **C4 non :** on ne modifie pas le cœur du projet pour une contrainte d'affichage.

Une variante hybride de C2 reste possible : tampon circulaire pour le direct, et le parent qui écrit en plus les observations dans un fichier pour la relecture. C'est C2 plus 2.7, avec un seul format.

## 6. Performances : mesures

Machine de revue : 2 cœurs, conteneur Linux, build normal, sortie terminal redirigée vers `/dev/null`. Les chiffres seront différents sur ta machine : à refaire en G0.

**La simulation seule :**

| Cas | `sim` (séquentiel) | `sim_proc` (processus) | Temps d'un pas de `sim_proc` |
|---|---|---|---|
| L = 30, α = 0,5, p = 0,3 (≈ 5 véhicules) | 410 000 pas/s | 5 300 pas/s | 190 µs |
| L = 200, α = 1, p = 0,3 (≈ 20 véhicules) | 75 000 pas/s | 2 700 pas/s | 380 µs |
| L = 500, route pleine au départ | 22 000 pas/s | 670 pas/s | 1,5 ms |
| anneau L = 500, N = 250 | 15 000 pas/s | 430 pas/s | 2,3 ms |

Avec 250 processus, un pas coûte environ 2,3 ms, soit à peu près 4,7 µs par véhicule et par phase. Ce coût vient des changements de contexte de la barrière, pas du calcul du modèle.

**Le transport d'une observation de 6 Kio** (environ 250 véhicules) :

| Transport | Coût par pas | Part d'un pas de `sim_proc` à 250 véhicules |
|---|---|---|
| tube (2.1) | 2,3 µs | 0,1 % |
| mémoire partagée + deux sémaphores, une place (2.2) | 26 µs | 1,1 % |
| copie seule (cœur de 2.4) | 0,05 µs | négligeable |

**L'œil et l'écran :** un écran se rafraîchit 60 fois par seconde, soit 16,7 ms par image, et on suit à l'œil quelques dizaines de pas par seconde au plus. `sim_proc` en produit des centaines à des milliers.

**Conclusions :**
- **Le transport ne coûte rien de mesurable,** quelle que soit l'option : au pire 1 % d'un pas.
- **En direct, c'est l'affichage qui fixe le rythme.** Soit la simulation ralentit à sa vitesse (mode 3.1, voulu), soit l'affichage saute des pas (mode 3.2).
- **Le coût qui comptera est ailleurs :**
  1. **Le dessin d'une image** quand le giratoire aura des centaines de cellules et d'entités. À mesurer en G0, avec le temps par image affiché dans la fenêtre. Une bibliothèque 2D accélérée dessine quelques centaines de formes par image sans difficulté, mais la mesure le dira.
  2. **La barrière de `sim_proc`,** dont le coût croît avec le nombre de processus. C'est la question du rapport (« le plus grand nombre raisonnable de processus »), et elle ne dépend pas de l'interface.
- **La taille des enregistrements** (2.7) : environ 16 octets par véhicule et par pas, soit 20 Mo pour 250 véhicules sur 5 000 pas. Acceptable.
- **Les threads dans l'affichage** ne sont pas justifiés par les performances : décoder quelques Kio par pas est négligeable.

## 7. Ce qu'il reste à trancher, dans l'ordre

1. **Le rôle de l'interface dans le chapitre SE.** Simple fenêtre robuste (C1) ou ressource partagée synchronisée par nous et démontrée (C2) ? C'est la question qui décide du reste.
2. **Les modes de temps voulus** : 3.1, 3.2, 3.3, ou une partie seulement.
3. **La bibliothèque**, après un essai de raylib et, si tu veux, de Dear ImGui.
4. **Les threads dans l'affichage** : non au départ, à rouvrir si un calcul lourd s'y ajoute.
