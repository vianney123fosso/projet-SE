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
