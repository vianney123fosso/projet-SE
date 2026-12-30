#!/bin/sh
# Balayage en α (tâche 2, §7) : même graine, mêmes autres paramètres, un compteurs.csv
# par valeur de α, rangé sous le nom compteurs_alpha_<α>.csv.
#
# usage : tools/balayage_alpha.sh "<valeurs de α>" [autres options de ./sim, sauf -a et -o]
# exemple : tools/balayage_alpha.sh "0.1 0.3 0.5" -T 1000 -p 0.3 -s 7
# Résultat : donnees/balayage_alpha/compteurs_alpha_<α>.csv

set -eu

if [ "$#" -lt 1 ]; then
    echo "usage : $0 \"<valeurs de α>\" [options de ./sim]" >&2
    exit 1
fi

alphas=$1
shift

cd "$(dirname "$0")/.."
[ -x ./sim ] || { echo "erreur : ./sim absent, lancer make" >&2; exit 1; }

dest=donnees/balayage_alpha
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$dest"

for a in $alphas; do
    ./sim -a "$a" -o "$tmp" "$@" > /dev/null
    mv "$tmp/compteurs.csv" "$dest/compteurs_alpha_$a.csv"
    echo "α = $a : $dest/compteurs_alpha_$a.csv"
done
