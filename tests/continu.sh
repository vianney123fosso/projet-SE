#!/bin/sh
# Mode continu -T 0 (tâche 9) : arrêt par commande, fermeture de l'affichage et Ctrl-C ; code 0,
# aucun processus restant (V12), CSV réduits à la ligne finale sauf --trace.
set -u
cd "$(dirname "$0")/.."
BIN=$(cd "${BIN:-.}" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
status=0

consumer() {   # $1 : nom, $2 : options de obs_dump
    printf '#!/bin/sh\nexec "%s/obs_dump" "$@" %s\n' "$BIN" "$2" > "$tmp/$1"
    chmod +x "$tmp/$1"
}
fail() { echo "continu : ÉCHEC : $*" >&2; status=1; }

consumer stop '--arret-apres 40'
consumer quit '--quitter-apres 40'
consumer follow ''
for exe in sim sim_proc; do
    for c in stop quit; do
        mkdir -p "$tmp/$exe-$c"
        timeout 60 "$BIN/$exe" --giratoire -a 0.5 -T 0 -o "$tmp/$exe-$c" -g "$tmp/$c" \
            > /dev/null 2> "$tmp/err" || fail "$exe $c : code $?"
        [ "$(grep -vc '^#' "$tmp/$exe-$c/trace.csv")" = 1 ] || fail "$exe $c : trace non réduite"
        [ "$(grep -vc '^#' "$tmp/$exe-$c/compteurs.csv")" = 2 ] || fail "$exe $c : compteurs"
    done
    # Ctrl-C : le programme est seul dans son groupe de processus.
    mkdir -p "$tmp/$exe-int"
    setsid "$BIN/$exe" --giratoire -a 0.5 -T 0 --trace -o "$tmp/$exe-int" -g "$tmp/follow" \
        > /dev/null 2> "$tmp/err" &
    pid=$!
    sleep 1
    kill -INT "$pid" 2> /dev/null || fail "$exe : terminé avant Ctrl-C"
    n=0
    while kill -0 "$pid" 2> /dev/null && [ "$n" -lt 100 ]; do sleep 0.1; n=$((n + 1)); done
    kill -KILL "$pid" 2> /dev/null && fail "$exe : Ctrl-C sans effet"
    wait "$pid" || fail "$exe : code $? après Ctrl-C"
    pgrep -g "$pid" > /dev/null && fail "$exe : processus restants"
    [ "$(grep -vc '^#' "$tmp/$exe-int/trace.csv")" -gt 1 ] || fail "$exe : --trace sans effet"
done
# Réinitialisation (tâche 12) : t repart de 0 et refait la même suite ; aucun processus restant.
consumer reset '--reinit-apres 40 --arret-apres 90'
for exe in sim sim_proc; do
    mkdir -p "$tmp/$exe-reset"
    setsid -w timeout 60 "$BIN/$exe" --giratoire -a 0.5 -b 0.15 -T 0 -o "$tmp/$exe-reset" \
        -g "$tmp/reset" > /dev/null 2> "$tmp/err" || fail "$exe reset : code $?"
    grep -q "réinitialisation" "$tmp/err" || fail "$exe : commande de réinitialisation absente"
    grep -q "^# reinitialisation" "$tmp/$exe-reset/compteurs.csv" || fail "$exe : coupure non marquée"
    "$BIN/obs_dump" --modele "$tmp/$exe-reset/direct.obs" > "$tmp/$exe.txt" ||
        fail "$exe : enregistrement illisible"
    [ "$(grep -c '^t=0 ' "$tmp/$exe.txt")" = 2 ] || fail "$exe : t = 0 attendu deux fois"
    [ "$(grep '^t=20 ' "$tmp/$exe.txt" | sort -u | wc -l)" = 1 ] ||
        fail "$exe : suite différente après réinitialisation"
    pgrep -f "$tmp/$exe-reset" > /dev/null && fail "$exe : processus restants"
done

[ "$status" = 0 ] && echo "continu (-T 0) : OK"
exit $status
