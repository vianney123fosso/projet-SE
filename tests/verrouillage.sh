#!/bin/sh
# Tâche 11 : --garantie 1 et --tolerante 1 refusés ensemble ; sim identique à sim_proc avec
# piétons, G1 + G2 et anti-famine.
set -u
cd "$(dirname "$0")/.."
BIN=${BIN:-.}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for exe in sim sim_proc; do
    "$BIN/$exe" --giratoire --garantie 1 --tolerante 1 -T 10 -o "$tmp" > /dev/null 2> "$tmp/err"
    code=$?
    [ "$code" = 1 ] && grep -q "s'excluent" "$tmp/err" ||
        { echo "$exe : --garantie 1 --tolerante 1 non refusé (code $code)" >&2; exit 1; }
done
echo "refus de --garantie 1 --tolerante 1 : OK"
for s in 1 2 3; do
    BIN=$BIN tools/compare_phases.sh --giratoire --priorite-anneau 1 -a 0.6 -b 0.2 \
        --garantie 1 --antifamine 1 -T 500 -s "$s" || exit 1
done
