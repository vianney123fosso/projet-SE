#!/bin/bash
# Décision B : un processus véhicule tué pendant la simulation (kill -9). Le parent doit
# constater la panne par le statut du fils (waitpid), s'arrêter avec un message et le code 1,
# et ne laisser aucun processus derrière lui.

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

setsid "$BIN/sim_proc" -L 200 -a 0.8 -p 0.3 -T 10000000 -o "$tmp" > /dev/null 2> "$tmp/erreurs.txt" &
pid=$!
sleep 1
# Le véhicule le plus récent vient d'entrer : il est loin de la sortie et ne disparaîtra pas
# de lui-même avant le kill. On réessaie si le kill arrive trop tard.
victime=
for _ in 1 2 3 4 5; do
    candidat=$(pgrep -n -P "$pid")
    if [ -n "$candidat" ] && kill -KILL "$candidat" 2>/dev/null; then
        victime=$candidat
        break
    fi
    sleep 0.2
done
[ -n "$victime" ] || { echo "aucun véhicule tué"; exit 1; }

# Le parent doit s'arrêter seul, bien avant 10 s.
for _ in $(seq 100); do
    kill -0 "$pid" 2>/dev/null || break
    sleep 0.1
done
if kill -0 "$pid" 2>/dev/null; then
    echo "le parent est toujours bloqué 10 s après la mort du véhicule"
    echo "mort d'un véhicule : ÉCHEC"
    exit 1
fi
wait "$pid"
code=$?
restants=$(vivants_du_groupe "$pid")
pid=
echo "code de retour : $code ; message : $(head -n 1 "$tmp/erreurs.txt") ; processus restants : $restants"
if [ "$code" -eq 1 ] && grep -q "^panne" "$tmp/erreurs.txt" && [ "$restants" -eq 0 ]; then
    echo "mort d'un véhicule : OK"
else
    echo "mort d'un véhicule : ÉCHEC"
    exit 1
fi
