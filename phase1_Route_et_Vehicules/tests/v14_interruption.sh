#!/bin/bash
# V14 : Ctrl-C au milieu d'une exécution longue, puis aucun processus restant.
# SIGINT est envoyé à tout le groupe de processus, comme le fait Ctrl-C dans un terminal.

set -u
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
pid=
# Garde-fou : si le test échoue, tuer le groupe pour ne rien laisser derrière soi.
trap '[ -n "$pid" ] && kill -KILL -- "-$pid" 2>/dev/null; rm -rf "$tmp"' EXIT

# setsid : la simulation a son propre groupe, dont l'identifiant est son pid.
setsid ./sim_proc -L 200 -a 0.8 -p 0.3 -T 10000000 -o "$tmp" > "$tmp/terminal.txt" 2> "$tmp/erreurs.txt" &
pid=$!
sleep 2
vivants=$(pgrep -g "$pid" | wc -l)
kill -INT -- "-$pid"
wait "$pid"
code=$?
pid=
sleep 1

echo "processus du groupe avant Ctrl-C : $vivants"
echo "code de retour : $code ; $(cat "$tmp/erreurs.txt")"
tail -n 2 "$tmp/terminal.txt" | cut -c1-60
restants=$(pgrep -x sim_proc | wc -l)
echo "processus sim_proc restants : $restants"
if [ "$code" -eq 0 ] && [ "$restants" -eq 0 ] && [ "$vivants" -gt 1 ]; then
    echo "V14 : OK"
else
    echo "V14 : ÉCHEC"
    exit 1
fi
