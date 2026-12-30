#!/bin/bash
# G2 (D34, D36 à D38) : ressource observable entre sim ou sim_proc et un consommateur lancé par
# -g. Les numéros sont ceux de docs/archives/CONSIGNES_TACHE5_2026-12-12.md, étape 4. Chaque
# scénario vérifie à la fin qu'il ne reste aucun processus non zombie dans le groupe de la simulation.

set -u
cd "$(dirname "$0")/.."
export BIN=${BIN:-.}          # dossier des exécutables, relatif à la racine (make check)
K1=${K1:-build/k1/normal}     # mêmes programmes avec OBS_SLOTS = 1
C=tests/consommateurs
base=$(mktemp -d)
tmp=$base                     # dossier de l'exécution en cours, changé par nouveau
numero=0
pid=
trap '[ -n "$pid" ] && kill -KILL -- "-$pid" 2>/dev/null; rm -rf "$base"' EXIT

echec() {
    echo "  ÉCHEC : $1"
    [ -s "$tmp/err" ] && head -n 5 "$tmp/err"
    echo "ressource observable : ÉCHEC"
    exit 1
}

# Processus non zombies du groupe de la simulation.
vivants() {
    ps -o stat= -g "$pid" | grep -vc '^Z'
}

# Dossier neuf pour l'exécution suivante : aucun fichier d'une exécution précédente.
nouveau() {
    numero=$((numero + 1))
    tmp=$base/$numero
    mkdir "$tmp"
}

# lancer <programme> <options...> : en arrière-plan, dans son propre groupe ; pid = parent.
lancer() {
    local exe=$1
    shift
    setsid "$exe" -o "$tmp" "$@" > "$tmp/out" 2> "$tmp/err" &
    pid=$!
}

# finir <code attendu> : fin du parent en moins de 20 s, code, aucun processus restant.
finir() {
    for _ in $(seq 200); do
        kill -0 "$pid" 2>/dev/null || break
        sleep 0.1
    done
    kill -0 "$pid" 2>/dev/null && echec "le parent ne se termine pas"
    wait "$pid" 2>/dev/null
    local code=$?
    [ "$code" -eq "$1" ] || echec "code $code, attendu $1"
    local restants
    restants=$(vivants)
    [ "$restants" -eq 0 ] || echec "$restants processus restants"
    pid=
}

# Affiche le pid du consommateur obs_dump, fils du parent.
attendre_consommateur() {
    for _ in $(seq 50); do
        pgrep -P "$pid" -x obs_dump && return 0
        sleep 0.1
    done
    return 1
}

# fin_obs <fichier> <cause> : fichier complet, marqueur de cette cause.
fin_obs() {
    "$BIN/obs_dump" "$tmp/$1" > "$tmp/texte" 2>> "$tmp/err" || echec "$1 refusé par obs_dump"
    tail -n 1 "$tmp/texte" | grep -q "^fin t=.* cause=$2\$" ||
        echec "$1 : $(tail -n 1 "$tmp/texte"), cause attendue : $2"
}

dernier_t() {
    tail -n 1 "$tmp/compteurs.csv" | cut -d, -f1
}

# Pas de ligne coupée, même dernier t dans les deux fichiers.
csv_complets() {
    awk -F, '!/^#/ && NF != 4 { exit 1 }' "$tmp/trace.csv" || echec "trace.csv : ligne coupée"
    awk -F, '!/^#/ && NF != 8 { exit 1 }' "$tmp/compteurs.csv" || echec "compteurs.csv : ligne coupée"
    [ "$(tail -n 1 "$tmp/trace.csv" | cut -d, -f1)" = "$(dernier_t)" ] ||
        echec "derniers t différents dans les CSV"
}

# csv_sans_g <programme> <options...> : mêmes CSV qu'une exécution sans -g.
csv_sans_g() {
    mkdir "$tmp/reference"
    local exe=$1
    shift
    "$exe" -o "$tmp/reference" "$@" > /dev/null || echec "exécution de référence"
    cmp "$tmp/reference/trace.csv" "$tmp/trace.csv" &&
        cmp "$tmp/reference/compteurs.csv" "$tmp/compteurs.csv" ||
        echec "CSV différents d'une exécution sans -g"
}

# Le consommateur <pid> n'a que 0, 1, 2, direct.obs (B16) et le tube de commande (--cmd-fd, dont
# il tient l'écriture seule). Un descripteur que ce script a
# lui-même reçu (make -j, terminal) ne vient pas de la simulation : il n'est pas compté.
descripteurs() {
    local fd n cible vus=0 cmd
    cmd=$(tr '\0' '\n' < "/proc/$1/cmdline" | sed -n '/^--cmd-fd$/{n;p;}')
    for fd in "/proc/$1/fd/"*; do
        n=${fd##*/}
        cible=$(readlink "$fd") || continue
        vus=$((vus + 1))
        [ "$n" -le 2 ] || [ "$cible" = "$tmp/direct.obs" ] ||
            [ "$cible" = "$(readlink "/proc/$$/fd/$n")" ] ||
            { [ "$n" = "$cmd" ] && [[ $cible == pipe:* ]] &&
              grep -q '^flags:.*1$' "/proc/$1/fdinfo/$n"; } ||
            echec "le consommateur hérite de $cible (descripteur $n)"
    done
    [ "$vus" -gt 0 ] || echec "descripteurs du consommateur illisibles"
}

message() {
    grep -q "$1" "$tmp/err" || echec "message « $1 » absent"
}

# Les listes d'options ci-dessous sont découpées en mots exprès.
# shellcheck disable=SC2086
{
echo "1. livraison complète, K_obs = 64 puis 1"
for bin in "$BIN" "$K1"; do
    for exe in sim sim_proc; do
        for cas in "-L 60 -a 0.8 -p 0.3 -T 500" "-A -L 60 -N 20 -p 0.3 -T 300 -w 100" \
                   "-L 500 -c pleine -a 1 -p 0.2 -T 300"; do
            nouveau
            lancer "$bin/$exe" $cas -g "$bin/obs_dump" -r "$tmp/ref.obs"
            finir 0
            cmp "$tmp/ref.obs" "$tmp/direct.obs" || echec "$bin/$exe $cas : flux différents"
            fin_obs direct.obs normale
        done
    done
done

# Un consommateur compilé avec un autre K_obs refuse le segment ; la simulation continue.
nouveau
lancer "$BIN/sim" -T 200 -g "$K1/obs_dump"
finir 0
message "segment de"

echo "2. consommateur lent"
nouveau
lancer "$BIN/sim_proc" -L 60 -a 0.8 -p 0.3 -T 100 -g $C/lent.sh -r "$tmp/ref.obs"
finir 0
cmp "$tmp/ref.obs" "$tmp/direct.obs" || echec "flux différents"
grep -q "panne\|affichage terminé" "$tmp/err" && echec "fausse panne signalée"

echo "3. arrêt, tampon plein, consommateur en pause"
nouveau
lancer "$BIN/sim_proc" -L 60 -a 0.8 -p 0.3 -T 10000000 -g $C/pause10.sh -r "$tmp/ref.obs"
sleep 1
kill -INT "$pid"
sleep 0.5
kill -0 "$pid" 2>/dev/null || echec "le parent n'attend pas l'affichage"
[ "$(vivants)" -eq 2 ] || echec "$(vivants) processus pendant l'attente, attendu 2"
csv_complets
kill -INT "$pid"
finir 0
fin_obs ref.obs interruption
# Borne d'avance (spec, §4) : 10 lues (t = 0 à 9), K_obs = 64 publiées, et une en attente.
[ "$(dernier_t)" -eq 74 ] || echec "dernier t : $(dernier_t), attendu 9 + 64 + 1 = 74"

echo "4. consommateur tué en cours de route"
options="-L 60 -a 0.8 -p 0.3 -T 300 -s 4"
nouveau
lancer "$BIN/sim_proc" $options -g $C/lent.sh
victime=$(attendre_consommateur) || echec "consommateur introuvable"
sleep 0.5
kill -KILL "$victime"
finir 0
message "affichage terminé"
csv_sans_g "$BIN/sim_proc" $options

echo "5. consommateur qui quitte, tampon jamais plein"
options="-L 60 -a 0.8 -p 0.3 -T 200 -s 5"
for exe in sim sim_proc; do
    nouveau
    lancer "$BIN/$exe" $options -g $C/quitte20.sh -r "$tmp/ref.obs"
    finir 0
    message "affichage terminé"
    fin_obs ref.obs normale
    csv_sans_g "$BIN/$exe" $options
done

echo "6. Ctrl-C envoyé à tout le groupe (sim_proc)"
nouveau
lancer "$BIN/sim_proc" -L 200 -a 0.8 -p 0.3 -T 10000000 -g "$BIN/obs_dump" -r "$tmp/ref.obs"
sleep 1
kill -INT -- "-$pid"
finir 0
csv_complets
fin_obs ref.obs interruption
fin_obs direct.obs interruption

echo "7. panne d'un véhicule ; véhicules sans accès au segment des observations"
nouveau
lancer "$BIN/sim_proc" -A -L 60 -N 20 -p 0.3 -T 10000000 -g "$BIN/obs_dump" -r "$tmp/ref.obs"
consommateur=$(attendre_consommateur) || echec "consommateur introuvable"
sleep 0.5
vehicule=$(pgrep -P "$pid" -x sim_proc | tail -n 1)
[ -n "$vehicule" ] || echec "aucun véhicule"
descripteurs "$consommateur"
grep -q memfd:observations "/proc/$pid/maps" || echec "segment absent chez le parent"
grep -q memfd:observations "/proc/$consommateur/maps" || echec "segment absent chez le consommateur"
grep -q memfd:observations "/proc/$vehicule/maps" && echec "un véhicule hérite de la projection"
for p in "$pid" "$vehicule"; do
    find "/proc/$p/fd" -lname '*memfd:observations*' | grep -q . && echec "descripteur ouvert ($p)"
done
kill -KILL "$vehicule"
finir 1
message "^panne"
fin_obs ref.obs panne
fin_obs direct.obs panne

echo "8. programme introuvable ou non exécutable"
for programme in ./nexiste_pas ./tests; do
    for exe in sim sim_proc; do
        nouveau
        lancer "$BIN/$exe" -c pleine -T 50 -g $programme
        finir 1
        message "impossible de lancer $programme"
        [ ! -s "$tmp/out" ] || echec "la simulation a démarré"
        grep -q "^0," "$tmp/trace.csv" && echec "des véhicules ont été créés"
    done
done

echo "9. parent tué"
nouveau
lancer "$BIN/sim_proc" -L 200 -a 0.8 -p 0.3 -T 10000000 -g "$BIN/obs_dump"
sleep 1
kill -KILL "$pid"
wait "$pid" 2>/dev/null
for _ in $(seq 10); do
    [ "$(vivants)" -eq 0 ] && break
    sleep 0.1
done
[ "$(vivants)" -eq 0 ] || echec "$(vivants) processus vivants 1 s après la mort du parent"
pid=
message "parent disparu"
"$BIN/obs_dump" "$tmp/direct.obs" > /dev/null 2>&1
code=$?
[ "$code" -eq 2 ] || echec "obs_dump direct.obs : code $code, attendu 2"

echo "10. sim avec -g, puis Ctrl-C"
nouveau
lancer "$BIN/sim" -L 200 -a 0.8 -p 0.3 -T 10000000 -g "$BIN/obs_dump" -r "$tmp/ref.obs"
consommateur=$(attendre_consommateur) || echec "consommateur introuvable"
sleep 1
descripteurs "$consommateur"
kill -INT -- "-$pid"
finir 0
csv_complets
fin_obs direct.obs interruption
}

echo "ressource observable : OK"
