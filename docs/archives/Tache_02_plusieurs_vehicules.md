# Spécification — Phase 2 : plusieurs véhicules sur une voie unique

Version : 2026-12-11, validée.
Base : tâche 1 (une route, un véhicule, un affichage), décisions D1–D17 de `journal.md`.

## 1. Objet

Faire circuler plusieurs véhicules sur une voie unique, avec les quatre règles de Nagel-Schreckenberg, des entrées et des sorties aux extrémités, et un affichage à chaque pas de temps.

## 2. Décisions

### Déjà en vigueur

| Décision | Conséquence dans le code |
|---|---|
| D1 route discrète linéaire | cases 0 … L−1, entrée en 0, sortie après L−1 |
| D4 ordre NaSch | accélération, décélération, aléa, déplacement, dans cet ordre |
| D6 accélération = 1 | v ← min(v + 1, v_max) |
| D7 freinage non borné | la décélération peut ramener v à 0 en un pas |
| D9 route ouverte | les véhicules entrent et sortent |
| D12 véhicules identiques, un par case | même v_max pour tous ; au plus L véhicules sur la route |
| D13 mise à jour synchrone | toutes les nouvelles vitesses sont calculées sur l'état à t avant tout déplacement |
| D14 état = (x, v) | aucun autre champ d'état dynamique dans le véhicule |
| D15 exclusion = axiome | vérifiée à chaque pas (V1, V2) |
| D17 une voie | pas de changement de voie |

### Nouvelles (consignées dans `journal.md`)

- **D18 — Écart lu sur la grille.** Le meneur n'est pas une donnée du véhicule : c'est une relation déduite de la configuration. L'écart d'un véhicule en x est le nombre de cases libres devant lui, lu dans la grille d'occupation, plafonné à v_max. Les cases d'indice ≥ L comptent comme libres. Si un véhicule est à portée, l'écart vaut x_m − x − 1 ; sinon il vaut v_max (cas du véhicule de tête compris). Aucune liste ordonnée des véhicules n'est maintenue. Raison : le même mécanisme servira pour plusieurs voies et pour les zones de conflit.
- **D19 — Réserve fixe de véhicules.** Tableau de N_MAX = L véhicules, chacun avec un champ `actif`. Un véhicule sorti passe à `actif = 0` ; son emplacement est réutilisable. Aucune allocation pendant la simulation. Une entrée qui ne trouve pas d'emplacement libre est un cas impossible (la case 0 libre implique au plus L − 1 véhicules actifs), contrôlé par `assert` (précisé par D32).
- **D20 — Arrivées.** À chaque pas, une arrivée avec la probabilité α (processus de Bernoulli, équivalent discret de Poisson). L'arrivée rejoint une file d'attente hors route de capacité Q_max. Si la file est pleine, l'arrivée est perdue et comptée.
- **D21 — Vitesse d'entrée.** Un véhicule entre en case 0 avec v = min(v_inj, écart), l'écart étant lu sur la grille après les déplacements. Raison : sans cette borne, un véhicule entré vite derrière un véhicule lent freine de v_inj à 0 au pas suivant (pas de collision, mais freinage brutal créé par la règle d'entrée). Avec la borne, ce véhicule ne subit aucun freinage forcé au pas suivant.
- **D22 — Tirage aléatoire sans état** (définition définitive, intègre D27). Chaque tirage est une fonction pure de (graine, id, t), sans générateur à état et sans `rand()`. L'id 0 est réservé au tirage d'arrivée ; les véhicules ont des id ≥ 1, attribués par un compteur unique sur toute la simulation (pas l'indice de l'emplacement). t est l'instant du pas en cours, avant t ← t + 1. Raison : le résultat ne dépend pas de l'ordre de parcours des véhicules, ce qui permet la comparaison avec la phase 3. Définition exacte, en arithmétique `uint64_t` (modulo 2^64) :

  ```c
  static uint64_t melange(uint64_t z)          /* finaliseur splitmix64 */
  {
      z += 0x9E3779B97F4A7C15ULL;
      z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
      z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
      return z ^ (z >> 31);
  }

  double tirage(uint64_t graine, uint64_t id, uint64_t t)   /* dans [0, 1) */
  {
      uint64_t z = graine ^ (id * 0xD1B54A32D192ED03ULL) ^ (t * 0x8CB92BA72F3D8DD7ULL);
      return (double)(melange(z) >> 11) * 0x1.0p-53;
  }
  ```

  Un tirage peut être appelé ou non sans changer les tirages suivants : il ne consomme rien.

  Valeur de contrôle pour un test unitaire : `tirage(1, 1, 0)` = 0.28224809303269816.

## 3. Données

Indicatif ; les noms peuvent suivre la convention de la tâche 1.

```c
typedef struct {
    int L, v_max;
    double p, alpha;
    int v_inj, Q_max;
    long T;
    uint64_t graine;
} Parametres;

typedef struct {
    uint64_t id;  /* numéro unique, croissant à chaque entrée (D27) */
    int x, v;
    int actif;
} Vehicule;

typedef struct {
    uint64_t t;   /* instant discret du pas en cours (D27) */
    Vehicule *veh;   /* N_MAX = L */
    int *occ;        /* occ[c] = indice dans veh, ou -1 */
    int file;        /* véhicules en attente d'entrée */
    long arrivees, entrees, sorties, perdues;
} Etat;
```

Fonction d'écart (D18) :

```c
int ecart(const int *occ, int L, int x, int v_max)
{
    int g = 0;
    while (g < v_max && (x + g + 1 >= L || occ[x + g + 1] == -1))
        g++;
    return g;
}
```

La nouvelle vitesse d'un véhicule doit être calculée dans une fonction isolée qui ne reçoit que son état, la grille à t, les paramètres et un tirage. Elle ne modifie rien d'autre.

## 4. Paramètres

| Nom | Option | Type | Défaut | Contrôle |
|---|---|---|---|---|
| L | `-L` | int | 30 | 1 … 512 |
| v_max | `-m` | int | 5 | 1 … 9 (affichage sur un chiffre) |
| p | `-p` | double | 0.0 | 0 … 1 |
| alpha | `-a` | double | 0.3 | 0 … 1 |
| v_inj | `-i` | int | 0 | 0 … v_max |
| Q_max | `-q` | int | 10 | ≥ 0 |
| T | `-T` | long | 50 | ≥ 0 |
| graine | `-s` | uint64_t | 1 | — |
| dossier de sortie | `-o` | chaîne | `../donnees` | dossier existant (R27) |

Lecture avec `getopt`. Valeur hors contrôle : message d'erreur et fin avec code 1. α doit pouvoir changer sans recompiler. La borne L ≤ 512 est celle de la phase 3 (L_MAX), appliquée dès maintenant.

## 5. Algorithme d'un pas

1. **Nouvelles vitesses**, sur l'état à t uniquement. Pour chaque véhicule actif :
   1. v' ← min(v + 1, v_max)
   2. v' ← min(v', ecart(occ, L, x, v_max))
   3. avec probabilité p : v' ← max(v' − 1, 0)

   Ranger les v' dans un tableau temporaire. Ne modifier aucune position ni la grille à cette étape.
2. **Déplacement** : pour chaque véhicule actif, x ← x + v', v ← v'.
3. **Sorties** : tout véhicule avec x ≥ L passe inactif ; sorties + 1.
4. **Grille** : reconstruire `occ` à partir des positions.
5. **Arrivée** : tirage ; si succès, arrivees + 1, puis file + 1 si file < Q_max, sinon perdues + 1.
6. **Entrée** : si occ[0] == −1 et file > 0 : activer un emplacement libre avec x = 0, v = min(v_inj, ecart(occ, L, 0, v_max)), nouvel id ; mettre à jour occ[0] ; file − 1 ; entrees + 1.
7. t ← t + 1, affichage et écriture des sorties fichiers.

Erreur à éviter : déplacer un véhicule puis calculer l'écart d'un autre avec la nouvelle position. C'est une mise à jour séquentielle, contraire à D13.

Pourquoi il n'y a jamais de collision : après l'étape 1, 0 ≤ v' ≤ écart, quelle que soit la vitesse précédente. Le véhicule reste donc strictement derrière la position à t de son meneur, et le meneur n'avance que vers l'avant. L'entrée ne se fait que sur une case libre. Les contrôles V1 et V2 vérifient cette propriété à chaque pas.

## 6. Contrôles et tests

Contrôles automatiques à chaque pas, activés par une option de compilation (`-DVERIFS`) :
- **V1 exclusion** : au plus un véhicule actif par case.
- **V2 ordre** : les véhicules actifs triés par position n'ont pas changé d'ordre relatif entre t et t + 1 (comparaison des id).
- **V3 bornes** : 0 ≤ v ≤ v_max, et v' ≤ écart pour chaque véhicule.
- **V4 conservation** : arrivees = entrees + file + perdues, et entrees + placed = sorties + véhicules actifs (`placed` : véhicules posés à la main au départ, R20 option 1).

Tests de scénario : programmes dans `tests/`, lancés par `make test`. V5 et V6 placent leur configuration de départ dans le code du test, sans arrivées (α = 0), et comparent la sortie à l'attendu.
- **V5 cas à la main** : L = 10, v_max = 3, p = 0, α = 0. Départ : A (x = 5, v = 2), B (x = 3, v = 2), C (x = 0, v = 0). Attendu :

        t=0  0..2.2....
        t=1  .1..1...3.
        t=2  ...2..2...

  À t = 2, A est sorti (8 + 3 ≥ 10).
- **V6 un véhicule, p = 0** : v_max atteint en v_max pas, puis constant. Même comportement que la tâche 1.
- **V7 reproductibilité** : même graine, traces identiques (`diff` des deux `trace.csv`).
- **V8 α = 0** : la route se vide et reste vide.
- **V9 taux d'arrivée** : T = 10 000, α ∈ {0.1, 0.5, 0.9}. Critère : |arrivees / T − α| ≤ 3 √(α(1 − α) / T) (trois écarts-types de la loi binomiale).
- **V10 entrée** : α = 1, p = 0, v_inj = v_max. V1 tient, et aucun véhicule n'a v' < v au pas qui suit son entrée.

## 7. Sorties

Terminal, une ligne par pas :

    t=  12 |..3...2.0..1....5...| route=5 file=1 sortis=7 perdus=0

`.` = case vide, chiffre = vitesse.

Fichiers (en-tête et colonnes réels, `src/output.c`) :
- en-tête de commentaire commun aux deux fichiers :
  `# tache 2 ; L=<L> v_max=<v_max> p=<p> alpha=<alpha> v_inj=<v_inj> Q_max=<Q_max> T=<T> graine=<graine> ; anneau=<0|1> depart=<vide|pleine|aleatoire|bouchon> N=<N> T0=<T0>`
- `trace.csv` : `t,id,x,v`, une ligne par véhicule actif, pour l'état à t = 0 puis après chaque pas (pour `t ≥ T0`), triées par id croissant dans chaque pas ;
- `compteurs.csv` : `t,arrivees,entrees,sorties,perdues,file,sur_route,passages`, aux mêmes instants que `trace.csv` (`passages` : véhicules ayant franchi `x = L`, sortie ou retour en 0 sur l'anneau, D29).

Script `balayage_alpha.sh` : lance la simulation pour une liste de valeurs de α (même graine, mêmes autres paramètres) et range chaque `compteurs.csv` sous un nom qui contient α.

## 8. Tâches de code

Chaque tâche se termine par un résultat visible et un critère de fin. Ne pas commencer une tâche avant que la précédente soit validée.

| Tâche | À faire | Résultat visible | Fin |
|---|---|---|---|
| 2.1 | Structures (§3), réserve de véhicules (D19), grille, fonction `ecart`, placement manuel de plusieurs véhicules, affichage d'un état avec l'écart de chaque véhicule | configuration V5 à t = 0 et écarts affichés (A : 3, B : 1, C : 2) | écarts conformes |
| 2.2 | Étape 1 synchrone (sans aléa), déplacement, reconstruction de la grille, V1–V3 | V5 jusqu'à t = 1 | t = 1 conforme, V6 passe |
| 2.3 | Sorties (étape 3) | V5 complet | t = 2 conforme |
| 2.4 | Fonction `tirage` exactement comme D22, aléa p | trajectoires bruitées | V7 passe |
| 2.5 | Arrivées, file bornée, entrée (D20, D21), compteurs, V4 | flux continu sur la route | V4, V8, V9, V10 passent |
| 2.6 | Paramètres en ligne de commande, `trace.csv`, `compteurs.csv`, `balayage_alpha.sh` | fichiers produits | fichiers relus et cohérents avec l'affichage |

## 9. Avant de lancer

- Si la tâche 1 utilise déjà `fork`, garder ce choix et le signaler avant la tâche 2.1.
- Dossier de la phase et réutilisation des modules de la tâche 1 : suivre la convention du dépôt.