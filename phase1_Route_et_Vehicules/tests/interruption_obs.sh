#!/bin/bash
# D35, D36 : Ctrl-C pendant un enregistrement (-r), pour sim et sim_proc. Le fichier se termine
# par le marqueur de cause « interruption », et contient le dernier pas des CSV.

set -u
cd "$(dirname "$0")/.."
BIN=${BIN:-.}   # dossier des exécutables, relatif à celui de la phase (make check)
tmp=$(mktemp -d)
pid=
trap '[ -n "$pid" ] && kill -KILL -- "-$pid" 2>/dev/null; rm -rf "$tmp"' EXIT

echec() {
    echo "Ctrl-C avec -r : ÉCHEC ($1)"
    exit 1
}

for exe in sim sim_proc; do
    setsid "$BIN/$exe" -L 200 -a 0.8 -p 0.3 -T 10000000 -o "$tmp" -r "$tmp/c.obs" \
        > /dev/null 2> "$tmp/erreurs.txt" &
    pid=$!
    sleep 0.5
    kill -INT -- "-$pid" || echec "$exe ne tournait plus"
    # Attente bornée : un programme qui ignorerait SIGINT remplirait le disque jusqu'à T.
    for _ in $(seq 50); do
        kill -0 "$pid" 2>/dev/null || break
        sleep 0.1
    done
    kill -0 "$pid" 2>/dev/null && echec "$exe tourne encore 5 s après SIGINT"
    wait "$pid"
    code=$?
    pid=
    [ "$code" -eq 0 ] || echec "$exe : code $code"

    "$BIN/obs_dump" "$tmp/c.obs" > "$tmp/c.txt" || echec "$exe : obs_dump, code $?"
    fin=$(tail -n 1 "$tmp/c.txt")
    t=$(tail -n 1 "$tmp/compteurs.csv" | cut -d, -f1)
    [ "$fin" = "fin t=$t cause=interruption" ] || echec "$exe : « $fin », dernier t des CSV : $t"
    echo "$exe : $fin"
done
echo "Ctrl-C avec -r : OK"
