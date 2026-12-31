#!/bin/sh
# Compare la version séquentielle (./sim) et la version multiprocessus (./sim_proc) : mêmes
# paramètres, même graine, trace.csv et compteurs.csv identiques octet par octet (D28).
# Chaque cas est relancé avec -r (D35) : CSV inchangés, observations identiques entre les deux
# versions, sauf le nombre de processus (obs_dump --modele).
#
# usage : tools/compare_phases.sh [options de ./sim, sauf -o et -r]   une comparaison
#         tools/compare_phases.sh                               suite V11 de la spec de la phase 3,
#                                                           plus bouchon, anneau et V13
# Code de retour : 0 si tout est identique, 1 sinon.

set -u
cd "$(dirname "$0")/.."
BIN=${BIN:-.}   # dossier des exécutables, relatif à la racine (make check)
for exe in sim sim_proc obs_dump; do
    [ -x "$BIN/$exe" ] || { echo "erreur : $BIN/$exe absent, lancer make" >&2; exit 1; }
done

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# Même cas avec -r. Les fichiers .obs et leur texte sont effacés aussitôt : jusqu'à 100 Mo.
compare_obs() {
    mkdir -p "$tmp/obs"
    for exe in sim sim_proc; do
        ref=$tmp/seq
        [ "$exe" = sim_proc ] && ref=$tmp/proc
        "$BIN/$exe" -o "$tmp/obs" -r "$tmp/obs/$exe.obs" "$@" > /dev/null ||
            { echo "[$*] ./$exe -r a échoué" >&2; return 1; }
        cmp "$ref/trace.csv" "$tmp/obs/trace.csv" &&
            cmp "$ref/compteurs.csv" "$tmp/obs/compteurs.csv" ||
            { echo "[$*] ./$exe : -r modifie les CSV" >&2; return 1; }
        "$BIN/obs_dump" --modele --etats "$tmp/obs/$exe.obs" > "$tmp/obs/$exe.txt" ||
            { echo "[$*] obs_dump refuse le fichier de ./$exe" >&2; return 1; }
        rm -f "$tmp/obs/$exe.obs"
    done
    cmp "$tmp/obs/sim.txt" "$tmp/obs/sim_proc.txt" ||
        { echo "[$*] observations différentes" >&2; return 1; }
    nb_obs=$(($(wc -l < "$tmp/obs/sim.txt") - 2))
    rm -f "$tmp/obs/sim.txt" "$tmp/obs/sim_proc.txt"
}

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
        compare_obs "$@" || return 1
        echo "[$*] identiques ($(wc -l < "$tmp/seq/trace.csv") lignes de trace, $nb_obs observations)"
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
