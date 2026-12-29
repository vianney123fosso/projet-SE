#!/bin/bash
# V14 : Ctrl-C au milieu d'une exécution longue, puis aucun processus restant.
# SIGINT est envoyé à tout le groupe de processus, comme le fait Ctrl-C dans un terminal.

set -u
cd "$(dirname "$0")/.."
BIN=${BIN:-.}   # dossier des exécutables, relatif à celui de la phase (make check)
tmp=$(mktemp -d)
pid=
# Garde-fou : si le test échoue, tuer le groupe pour ne rien laisser derrière soi.
trap '[ -n "$pid" ] && kill -KILL -- "-$pid" 2>/dev/null; rm -rf "$tmp"' EXIT

# Processus non zombies du groupe $1. Un zombie est déjà terminé : il attend seulement que le
# processus qui l'a adopté le récupère par wait, ce qui peut tarder.
vivants_du_groupe() {
    ps -o stat= -g "$1" | grep -vc '^Z'
}

# setsid : la simulation a son propre groupe, dont l'identifiant est son pid.
setsid "$BIN/sim_proc" -L 200 -a 0.8 -p 0.3 -T 10000000 -o "$tmp" > "$tmp/terminal.txt" 2> "$tmp/erreurs.txt" &
pid=$!
sleep 2
# Les véhicules naissent et meurent pendant que ps parcourt /proc : une seule photo peut en
# manquer presque tous. On recommence jusqu'à voir au moins un véhicule en plus du parent.
for _ in $(seq 20); do
    vivants=$(vivants_du_groupe "$pid")
    [ "$vivants" -gt 1 ] && break
done
kill -INT -- "-$pid"
# Attente bornée : un sim_proc qui ignorerait SIGINT bloquerait le test et remplirait /tmp (B15).
for _ in $(seq 50); do
    kill -0 "$pid" 2>/dev/null || break
    sleep 0.1
done
if kill -0 "$pid" 2>/dev/null; then
    echo "erreur : sim_proc tourne encore 5 s après SIGINT"
    kill -KILL -- "-$pid" 2>/dev/null
    echo "V14 : ÉCHEC"
    exit 1
fi
wait "$pid"
code=$?
sleep 1

echo "processus du groupe avant Ctrl-C : $vivants"
echo "code de retour : $code ; $(cat "$tmp/erreurs.txt")"
tail -n 2 "$tmp/terminal.txt" | cut -c1-60
restants=$(vivants_du_groupe "$pid")
echo "processus du groupe restants : $restants"
if [ "$code" -eq 0 ] && [ "$restants" -eq 0 ] && [ "$vivants" -gt 1 ]; then
    pid=
    echo "V14 : OK"
else
    echo "V14 : ÉCHEC"
    exit 1
fi
