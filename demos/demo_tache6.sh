#!/bin/sh
# Démonstration de la tâche 6 : route à une voie affichée en direct.
set -eu
cd "$(dirname "$0")/.."
make -s all visu
mkdir -p donnees
exec ./sim_proc -L 60 -a 0.6 -p 0.3 -T 500 -g ./visu/visu
