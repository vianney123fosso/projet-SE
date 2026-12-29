#!/bin/bash
# D37 : Ctrl-C sur ./sim. Le pas en cours se termine, les fichiers sont complets, code 0.

set -u
cd "$(dirname "$0")/.."
BIN=${BIN:-.}   # dossier des exécutables, relatif à celui de la phase (make check)
tmp=$(mktemp -d)
pid=
trap '[ -n "$pid" ] && kill -KILL -- "-$pid" 2>/dev/null; rm -rf "$tmp"' EXIT

echec() {
    echo "interruption de sim : ÉCHEC ($1)"
    exit 1
}

# L = 200 et α = 0.8 : la route n'est jamais vide après quelques pas, donc le dernier pas
# apparaît aussi dans trace.csv.
setsid "$BIN/sim" -L 200 -a 0.8 -p 0.3 -T 10000000 -o "$tmp" > /dev/null 2> "$tmp/erreurs.txt" &
pid=$!
sleep 0.5
kill -INT -- "-$pid" || echec "sim ne tournait plus"
# Attente bornée : un sim qui ignorerait SIGINT remplirait le disque jusqu'à T.
for _ in $(seq 50); do
    kill -0 "$pid" 2>/dev/null || break
    sleep 0.1
done
kill -0 "$pid" 2>/dev/null && echec "sim tourne encore 5 s après SIGINT"
wait "$pid"
code=$?
pid=

[ "$code" -eq 0 ] || echec "code de retour $code"
grep -q '^interruption (SIGINT)' "$tmp/erreurs.txt" || echec "message d'interruption absent"
for f in trace:4 compteurs:8; do
    nom=${f%:*}.csv
    champs=${f#*:}
    [ -s "$tmp/$nom" ] || echec "$nom : fichier absent ou vide"
    [ -z "$(tail -c 1 "$tmp/$nom")" ] || echec "$nom : dernière ligne coupée"
    awk -F, -v n="$champs" '!/^#/ && NF != n { exit 1 }' "$tmp/$nom" ||
        echec "$nom : ligne sans $champs champs"
done
t_trace=$(tail -n 1 "$tmp/trace.csv" | cut -d, -f1)
t_compteurs=$(tail -n 1 "$tmp/compteurs.csv" | cut -d, -f1)
case "$t_compteurs" in ''|*[!0-9]*) echec "dernier t invalide dans compteurs.csv : « $t_compteurs »" ;; esac
[ "$t_trace" = "$t_compteurs" ] || echec "dernier t : $t_trace et $t_compteurs"
echo "code $code ; $(cat "$tmp/erreurs.txt") ; dernier t des deux fichiers : $t_trace"
echo "interruption de sim : OK"
