# Outils : figures et analyses

Scripts Python qui lisent les sorties de la simulation (`donnees/*.csv`) et produisent
les figures du rapport (`rapport/figures/*.pdf`).

Règles :
- une figure du rapport = un script, relançable à tout moment ;
- le script lit les paramètres et la graine dans l'en-tête du CSV et les reporte ;
- aucune figure n'est retouchée à la main.

Installation : `python3 -m pip install -r outils/requirements.txt`

| Script | Figure produite | Données lues | Section du rapport |
|--------|-----------------|--------------|--------------------|
| `mesures_anneau.py` (provisoire, D5 ouverte) | aucune : CSV seulement (`matplotlib` ne se charge pas sur la machine le 11/12 : conflit de version avec NumPy 2) | lance `phase1_Route_et_Vehicules/sim` ; écrit `donnees/anneau/diagramme_p<p>.csv`, `donnees/anneau/bouchon_route.csv`, `bouchon_anneau.csv`. Diagramme : `J = (passages(T) − passages(T0)) / (T − T0)`. Bouchon : débit = pente des moindres carrés du rang `k` du passage en fonction de son instant `t_k`, sur les `K = N/2` premiers passages au milieu de la zone libre | à décider avec D5 |
