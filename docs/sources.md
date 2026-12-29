# Registre des sources

Statuts :
- `vérifiée (existence)` : la référence existe (titre, auteurs, revue confirmés) ;
- `lue` : le passage utilisé a été lu, endroit noté dans `lectures/` ;
- `à vérifier` : signalée mais pas encore confirmée.

Une source n'est citée dans le rapport pour un résultat précis que si elle est `lue`.
La clé est celle de `rapport/references.bib`.

| Clé | Référence | Utilisée pour | Statut |
|-----|-----------|---------------|--------|
| `nagel1992` | Nagel, Schreckenberg, A cellular automaton model for freeway traffic, J. Phys. I France 2, 2221 (1992) | modèle NaSch | vérifiée (existence) |
| `barlovic1998` | Barlović, Santen, Schadschneider, Schreckenberg, Metastable states in cellular automata for traffic flow, Eur. Phys. J. B 5, 793 (1998), arXiv:cond-mat/9804170 | modèle VDR | vérifiée (existence) |
| `schreckenberg1995` | Schreckenberg, Schadschneider, Nagel, Ito, Discrete stochastic models for traffic flow, arXiv:cond-mat/9412045 | résultat exact vmax = 1 | vérifiée (existence) ; DOI de revue 10.1103/PhysRevE.51.2939 indiqué en « Related DOI » sur arXiv (vu le 11/12) |
| `chowdhury2000` | Chowdhury, Santen, Schadschneider, Statistical physics of vehicular traffic and some related systems, Physics Reports 329, 199–329 (2000), arXiv:cond-mat/0007053 | revue générale | vérifiée (existence) |
| `maerivoet2005` | Maerivoet, De Moor, Cellular automata models of road traffic, Physics Reports 419, 1–64 (2005), arXiv:physics/0509082 | notations, mesures | vérifiée (existence) |
| `rajewsky1998` | Rajewsky, Santen, Schadschneider, Schreckenberg, The asymmetric exclusion process: comparison of update procedures, J. Stat. Phys. 92, 151–194 (1998) | importance du schéma de mise à jour | vérifiée (existence) |
| `evans1999` | Evans, Rajewsky, Speer, Exact solution of a cellular automaton for traffic, arXiv:cond-mat/9810306 | vmax = 1 ↔ ASEP parallèle, bords ouverts | vérifiée (existence) ; revue et année de publication à vérifier |
| `cheybani2000` | Cheybani, Kertész, Schreckenberg, The nondeterministic Nagel-Schreckenberg traffic model with open boundary conditions, arXiv:cond-mat/0006223 | bords ouverts | vérifiée (existence) ; DOI de revue 10.1103/PhysRevE.63.016108 indiqué en « Related DOI » sur arXiv (vu le 11/12) |
| `cheybani2000b` | Cheybani, Kertész, Schreckenberg, Stochastic boundary conditions in the deterministic Nagel-Schreckenberg traffic model, arXiv:cond-mat/0006221 | bords ouverts stochastiques, cas déterministe | vérifiée (existence) ; DOI de revue 10.1103/PhysRevE.63.016107 indiqué en « Related DOI » sur arXiv (vu le 11/12) |
| `fouladvand2004` | Fouladvand, Sadjadi, Shaebani, Characteristics of vehicular traffic flow at a roundabout, Phys. Rev. E 70, 046132 (2004), arXiv:cond-mat/0309560 | giratoire en automate cellulaire | vérifiée (existence) |
| `velasquez2018` | Velásquez-Aguilar et al., Traffic flow behavior at a single-lane urban roundabout, Int. J. Mod. Phys. C 29, 1850026 (2018) | phases dont blocage total | vérifiée (existence) |
| `vasconcelos2012` | Vasconcelos et al., Estimating the parameters of Cowan's M3 headway distribution for roundabout capacity analyses, Baltic J. Road Bridge Eng. 7(4), 261–268 (2012) | loi M3, cas M1 | vérifiée (existence) |
| `coffman1971` | Coffman, Elphick, Shoshani, System deadlocks, ACM Computing Surveys 3(2), 67–78 (1971) | conditions de l'interblocage | vérifiée (existence) |
| `downey2016` | Downey, The Little Book of Semaphores, Green Tea Press, v2.2.1 (2016) | barrière, producteur/consommateur | vérifiée (existence) |
| `steele2014` | Steele, Lea, Flood, Fast splittable pseudorandom number generators, OOPSLA 2014 (SPLASH '14), ACM, p. 453–472, DOI 10.1145/2660193.2660195 ; même article dans ACM SIGPLAN Notices 49(10), p. 453–472, DOI 10.1145/2714064.2660195 | générateur SplitMix (D27) | vérifiée (existence) : notices Crossref des deux DOI lues le 11/12, liées par « is-identical-to » ; article non lu (page ACM refusée), donc la constante 0x9e3779b97f4a7c15 n'est pas vérifiée dans l'article |
| `vigna2015splitmix` | Vigna, splitmix64.c, code de référence, 2015, domaine public, https://prng.di.unimi.it/splitmix64.c | constantes et décalages du finaliseur (D27) | lue le 11/12 : `next()` ajoute 0x9e3779b97f4a7c15, puis décalages 30, 27, 31 et multiplicateurs 0xbf58476d1ce4e5b9, 0x94d049bb133111eb, identiques à `melange` dans `alea.c` ; l'en-tête cite le DOI 10.1145/2714064.2660195 |
| `stafford2011` | Stafford, Better bit mixing — improving on MurmurHash3's 64-bit finalizer, billet de blog, 28/09/2011, http://zimbry.blogspot.com/2011/09/better-bit-mixing-improving-on.html | origine des deux multiplicateurs du finaliseur (D27) | lue le 11/12 : ligne Mix13 de la table « Mixer parameters » : 30, 0xbf58476d1ce4e5b9, 27, 0x94d049bb133111eb, 31 |
| `appert-santen` | Appert, Santen, acproc3.pdf (2001), fourni par Vianney ; sections citées dans `docs/validation.md` : §2.1–2.3, §3.1–3.2 | référence VDR, critères de validation | à vérifier (titre exact : à vérifier ; aucune note dans `docs/lectures/`) |
| `knospe2000` | Knospe et al., 2000 (référence complète : à vérifier) ; citée dans `docs/validation.md` | densité locale, temps intervéhiculaires, classement de l'écoulement libre | à vérifier |
| `knospe2002` | Knospe et al., 2002 (référence complète : à vérifier) ; citée dans `docs/validation.md` (§III–IV) | temps intervéhiculaires, relation vitesse–distance | à vérifier |
| `knospe2004` | Knospe et al., 2004 (référence complète : à vérifier) ; citée dans `docs/validation.md` (§II, §III, §V.A, §V.C) | capteur virtuel, unités d'exemple NaSch, diagramme fondamental, `cc`, `t_h`, bouchons | à vérifier |
| `neubert1999` | Neubert et al., 1999 (référence complète : à vérifier) ; citée dans `docs/validation.md` (§III, éq. (3), Fig. 11) | corrélation croisée, temps intervéhiculaires | à vérifier |
| `lee2004` | Lee et al., 2004 (référence complète : à vérifier) ; citée dans `docs/validation.md` (§4.3) | modèles à décélération limitée | à vérifier |

Constantes C1 = 0xD1B54A32D192ED03 et C2 = 0x8CB92BA72F3D8DD7 de D27 : choisies par Vianney,
sans source. Seule propriété requise : être impaires, donc inversibles modulo 2⁶⁴ (vérifié
le 11/12). Le rapport le dit tel quel.
