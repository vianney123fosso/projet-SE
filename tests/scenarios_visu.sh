#!/bin/bash
# G4, contrôle visuel : les cinq scénarios de l'étape 7, à faire à la main dans la fenêtre. Après
# chacun, le script vérifie le code de retour et compte les processus restants. Manuel, hors de
# make check. Usage : make && make visu, puis tests/scenarios_visu.sh [numéro...]

set -um   # -m : chaque simulation a son groupe et reçoit seule les Ctrl-C du terminal
cd "$(dirname "$0")/.."
[ -x ./sim_proc ] && [ -x visu/visu ] || { echo "lancer d'abord : make && make visu"; exit 1; }
sortie=$(mktemp -d)
trap 'rm -rf "$sortie"' EXIT
trap : INT
echecs=0

# Processus non zombies du groupe.
vivants() {
    ps -o pgid=,stat= | awk -v g="$1" '$1 == g && $2 !~ /^Z/ { n++ } END { print n + 0 }'
}

# scenario <numéro> <code attendu> <pas> <consigne>
scenario() {
    local n=$1 attendu=$2 pas=$3 consigne=$4
    [ "${#choix[@]}" -eq 0 ] || [[ " ${choix[*]} " == *" $n "* ]] || return 0
    echo
    echo "--- Scénario $n ---"
    echo "$consigne"
    read -rp "Entrée pour lancer " || exit 1
    rm -f "$sortie/pid"
    local tueur=
    if [ "$n" -eq 5 ]; then
        (sleep 5; kill -KILL "$(cat "$sortie/pid")") 2>/dev/null &
        tueur=$!
    fi
    # Le pid du parent est celui du groupe : exec garde le pid du shell intermédiaire.
    bash -c 'echo $$ > "$1/pid"; exec ./sim_proc -L 60 -a 0.6 -p 0.3 -T "$2" -o "$1" -g visu/visu' \
        _ "$sortie" "$pas" > /dev/null
    local code=$? groupe
    if [ -n "$tueur" ]; then
        kill "$tueur" 2>/dev/null
        wait "$tueur" 2>/dev/null || true
    fi
    groupe=$(cat "$sortie/pid")
    if [ "$(vivants "$groupe")" -ne 0 ]; then
        echo "parent terminé ; en attente de la fermeture de la fenêtre"
        while [ "$(vivants "$groupe")" -ne 0 ]; do
            sleep 0.2
        done
    fi
    if [ "$code" -eq "$attendu" ]; then
        echo "scénario $n : OK (code $code, 0 processus restant)"
    else
        echo "scénario $n : ÉCHEC (code $code, attendu $attendu)"
        echecs=$((echecs + 1))
    fi
}

choix=("$@")
scenario 1 0 60 "Laisser la simulation finir (12 s). Vérifier « fin de la simulation », puis fermer la fenêtre."
scenario 2 0 300 "Fermer la fenêtre en cours de route : la simulation finit seule."
scenario 3 0 1000000 "Cliquer sur « Arrêter » : la simulation est interrompue et la fenêtre se ferme."
scenario 4 0 1000000 "Espace (pause), attendre quelques secondes, puis deux Ctrl-C dans ce terminal."
scenario 5 137 1000000 "Attendre 5 s : le parent est tué. Vérifier « parent disparu », puis fermer la fenêtre."

echo
[ "$echecs" -eq 0 ] && echo "scénarios : OK" || { echo "scénarios : $echecs ÉCHEC(S)"; exit 1; }
