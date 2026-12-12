#!/bin/bash
# R18 : si le processus « simulation » est tué brutalement (kill -9), aucun processus
# véhicule ne doit lui survivre (prctl(PR_SET_PDEATHSIG, SIGKILL) dans chaque fils).

set -u
cd "$(dirname "$0")/.."
BIN=${BIN:-.}   # dossier des exécutables, relatif à celui de la phase (make check)
tmp=$(mktemp -d)
pid=
trap '[ -n "$pid" ] && kill -KILL -- "-$pid" 2>/dev/null; rm -rf "$tmp"' EXIT

# Processus non zombies du groupe $1. Un zombie est déjà terminé : il attend seulement que le
# processus qui l'a adopté le récupère par wait, ce qui peut tarder.
vivants_du_groupe() {
    ps -o stat= -g "$1" | grep -vc '^Z'
}

setsid "$BIN/sim_proc" -L 200 -a 0.8 -p 0.3 -T 10000000 -o "$tmp" > /dev/null 2>&1 &
pid=$!
sleep 2
fils=$(pgrep -P "$pid" | wc -l)
kill -KILL "$pid"           # le parent seul, pas le groupe
wait "$pid" 2>/dev/null
sleep 1
restants=$(vivants_du_groupe "$pid")
echo "véhicules vivants avant kill -9 du parent : $fils ; processus restants après : $restants"
if [ "$fils" -gt 0 ] && [ "$restants" -eq 0 ]; then
    pid=
    echo "mort du parent : OK"
else
    echo "mort du parent : ÉCHEC"
    exit 1
fi
