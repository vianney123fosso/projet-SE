#!/bin/sh
# Compare la version séquentielle (./sim) et la version multiprocessus (./sim_proc) : mêmes
# paramètres, même graine, trace.csv et compteurs.csv identiques octet par octet (D28).
#
# usage : ./compare_phases.sh [options de ./sim, sauf -o]   une comparaison
#         ./compare_phases.sh                               suite V11 de la spec de la phase 3,
#                                                           plus bouchon, anneau et V13
# Code de retour : 0 si tout est identique, 1 sinon.

set -u
cd "$(dirname "$0")"
BIN=${BIN:-.}   # dossier des exécutables, relatif à celui de la phase (make check)
for exe in sim sim_proc; do
    [ -x "$BIN/$exe" ] || { echo "erreur : $BIN/$exe absent, lancer make" >&2; exit 1; }
done

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

compare() {
    mkdir -p "$tmp/seq" "$tmp/proc"
    "$BIN/sim" -o "$tmp/seq" "$@" > /dev/null || { echo "[$*] ./sim a échoué" >&2; return 1; }
    "$BIN/sim_proc" -o "$tmp/proc" "$@" > "$tmp/proc/terminal.txt" ||
        { echo "[$*] ./sim_proc a échoué" >&2; return 1; }
    if ! grep -q '^echecs_fork=0$' "$tmp/proc/terminal.txt"; then
        echo "[$*] échecs de fork : comparaison sans objet (R8)" >&2
        return 1
    fi
    if cmp -s "$tmp/seq/trace.csv" "$tmp/proc/trace.csv" &&
       cmp -s "$tmp/seq/compteurs.csv" "$tmp/proc/compteurs.csv"; then
        echo "[$*] identiques ($(wc -l < "$tmp/seq/trace.csv") lignes de trace)"
        return 0
    fi
    echo "[$*] DIFFÉRENTS :"
    diff "$tmp/seq/trace.csv" "$tmp/proc/trace.csv" | head -5
    diff "$tmp/seq/compteurs.csv" "$tmp/proc/compteurs.csv" | head -5
    return 1
}

if [ "$#" -gt 0 ]; then
    compare "$@"
    exit $?
fi

status=0
for seed in 1 2 3 4 5; do
    compare -L 30 -a 0.5 -p 0.3 -T 500 -s "$seed" || status=1
done
for seed in 1 2 3 4 5; do
    compare -L 30 -a 1 -i 5 -p 0.3 -T 500 -s "$seed" || status=1
done
# Configurations de départ et anneau (décisions C et E du 11/12).
compare -L 60 -c bouchon -N 30 -a 0 -p 0.3 -T 300 || status=1
for seed in 1 2 3; do
    compare -A -L 60 -N 20 -p 0.3 -T 500 -w 100 -s "$seed" || status=1
done
# V13 : charge, entrée saturée puis route pleine au départ (500 processus).
compare -L 500 -a 1 -p 0.2 -T 5000 || status=1
compare -L 500 -c pleine -a 1 -p 0.2 -T 5000 || status=1
exit $status
