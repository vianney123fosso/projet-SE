#!/bin/bash
# Tâche 3.3 : échecs de fork. On abaisse la limite du nombre de processus de l'utilisateur
# (ulimit -u, sous-shell seulement) pour que fork échoue en cours de simulation. La limite
# porte sur les fils d'exécution (threads) de l'utilisateur, pas seulement les processus.
# Attendu : la simulation va au bout, echecs_fork > 0, aucun processus restant.

set -u
cd "$(dirname "$0")/.."
BIN=${BIN:-.}   # dossier des exécutables, relatif à celui de la phase (make check)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

deja=$(ps -L -u "$(id -u)" --no-headers | wc -l)
(
    ulimit -u $((deja + 5))
    exec "$BIN/sim_proc" -L 60 -a 1 -i 5 -p 0.1 -T 300 -o "$tmp" > "$tmp/terminal.txt" 2> "$tmp/erreurs.txt"
)
code=$?
echecs=$(sed -n 's/^echecs_fork=//p' "$tmp/terminal.txt")
restants=$(pgrep -x sim_proc | wc -l)
echo "limite : $((deja + 5)) fils d'exécution ; code de retour : $code ; echecs_fork = $echecs ;" \
     "messages fork : $(grep -c '^fork' "$tmp/erreurs.txt") ; restants : $restants"
grep "^t= 300" "$tmp/terminal.txt" | cut -c1-40
if [ "$code" -eq 0 ] && [ "${echecs:-0}" -gt 0 ] && [ "$restants" -eq 0 ]; then
    echo "échecs de fork : OK"
else
    echo "échecs de fork : ÉCHEC"
    exit 1
fi
