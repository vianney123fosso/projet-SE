#!/bin/bash
# G4 : la source « tampon » de visu (visu/source.c), sans fenêtre, lue par lecteur_visu à la
# place de visu : livraison complète, marqueur, arrêt, pause, parent disparu.

set -u
cd "$(dirname "$0")/.."
BIN=${BIN:-build/normal}
[ "$BIN" = . ] && BIN=build/normal
K1=${K1:-build/k1/normal}
base=$(mktemp -d)
tmp=$base
numero=0
pid=
trap '[ -n "$pid" ] && kill -KILL -- "-$pid" 2>/dev/null; rm -rf "$base"' EXIT

echec() {
    echo "  ÉCHEC : $1"
    [ -s "$tmp/err" ] && head -n 5 "$tmp/err"
    echo "source directe : ÉCHEC"
    exit 1
}

vivants() {
    ps -o stat= -g "$pid" | grep -vc '^Z'
}

# lancer <programme> <options...> : dossier neuf, en arrière-plan, dans son propre groupe.
lancer() {
    numero=$((numero + 1))
    tmp=$base/$numero
    mkdir "$tmp"
    local exe=$1
    shift
    setsid "$exe" -o "$tmp" "$@" > "$tmp/out" 2> "$tmp/err" &
    pid=$!
}

# finir <code attendu> : fin du groupe entier en moins de 20 s.
finir() {
    for _ in $(seq 200); do
        [ "$(vivants)" -eq 0 ] && break
        sleep 0.1
    done
    [ "$(vivants)" -eq 0 ] || echec "$(vivants) processus restants après 20 s"
    wait "$pid" 2>/dev/null
    local code=$?
    pid=
    [ "$code" -eq "$1" ] || echec "code $code, attendu $1"
    grep -q "lecteur_visu : ÉCHEC\|Sanitizer\|runtime error" "$tmp/err" && echec "lecteur_visu"
}

message() {
    grep -q "$1" "$tmp/err" || echec "message « $1 » absent"
}

flux_identiques() {
    cmp "$tmp/ref.obs" "$tmp/direct.obs" || echec "flux différents"
}

echo "1. livraison complète et marqueur, K_obs = 64 puis 1"
for bin in "$BIN" "$K1"; do
    for exe in sim sim_proc; do
        lancer "$bin/$exe" -L 60 -a 0.8 -p 0.3 -T 500 -g "$bin/lecteur_visu" -r "$base/ref.obs"
        finir 0
        mv "$base/ref.obs" "$tmp/ref.obs"
        flux_identiques
        message "^fin : terminée, 501 observations, 501 gardées"
    done
done

echo "2. plus de M_obs = 1000 observations : les plus anciennes sont oubliées"
lancer "$BIN/sim" -A -L 60 -N 20 -p 0.3 -T 2500 -g "$BIN/lecteur_visu" -r "$base/ref.obs"
finir 0
mv "$base/ref.obs" "$tmp/ref.obs"
flux_identiques
message "^fin : terminée, 2501 observations, 1000 gardées"

echo "3. arrêt demandé par l'affichage"
for exe in sim sim_proc; do
    export VISU_ARRET=30
    lancer "$BIN/$exe" -L 60 -a 0.8 -p 0.3 -T 10000000 -g "$BIN/lecteur_visu"
    unset VISU_ARRET
    finir 0
    message "^fin : interrompue"
done

echo "4. pause, tampon plein, puis Ctrl-C et reprise"
export VISU_PAUSE=10
lancer "$BIN/sim_proc" -L 60 -a 0.8 -p 0.3 -T 10000000 -g "$BIN/lecteur_visu"
unset VISU_PAUSE
sleep 1
kill -INT "$pid"
finir 0
message "^après la pause : interrompue, avance 64"
message "^fin : interrompue, 74 observations"

echo "5. panne d'un véhicule"
lancer "$BIN/sim_proc" -A -L 60 -N 20 -p 0.3 -T 10000000 -g "$BIN/lecteur_visu"
sleep 1
kill -KILL "$(pgrep -P "$pid" -x sim_proc | tail -n 1)"
finir 1
message "^fin : panne"

echo "6. parent tué, pendant la lecture puis pendant une pause"
for pause in -1 10; do
    export VISU_PAUSE=$pause
    lancer "$BIN/sim_proc" -L 60 -a 0.8 -p 0.3 -T 10000000 -g "$BIN/lecteur_visu"
    unset VISU_PAUSE
    sleep 1
    kill -KILL "$pid"
    wait "$pid" 2>/dev/null   # ici, pour que bash n'annonce pas cette mort
    finir 137
    message "^fin : parent disparu"
done
message "^après la pause : parent disparu, avance 64"
message "^fin : parent disparu, 74 observations"

echo "source directe : OK"
