#!/bin/sh
# Campagne de mesures S1 à S6 (R77, R79) : 500 pas de chauffe, 5000 pas mesurés, graines 1..30.
# usage : scripts/campagne_mesures.sh [--rapide]   (--rapide : 5 graines)
# Variables : BIN (exécutables), SORTIE (dossier des CSV), JOBS (exécutions parallèles, S1, S3-S5).
# S6 est chronométré sans parallélisme. S1, L = 100 et les grilles de alpha, p, beta, (eps, H) sont
# PROVISOIRES : R77 ne les fixe pas.
set -eu
export LC_ALL=C   # point décimal dans les CSV
cd "$(dirname "$0")/.."
BIN=${BIN:-build/normal}
SORTIE=${SORTIE:-donnees/campagne}
JOBS=${JOBS:-$(nproc)}
GRAINES=30
case "${1:-}" in
    "") ;;
    --rapide) GRAINES=5 ;;
    *) echo "usage : $0 [--rapide]" >&2; exit 1 ;;
esac
for exe in sim sim_proc campagne mesure_ambulance; do
    [ -x "$BIN/$exe" ] || { echo "erreur : $BIN/$exe absent (make campagne)" >&2; exit 1; }
done

mkdir -p "$SORTIE"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
FENETRE="-w 500 -T 5500"
L=100
: > "$tmp/jobs"

# config scénario nom alpha p beta epsilon H options... : une ligne par graine.
config() {
    cle="$1,$2,$3,$4,$5,$6,$7"
    shift 7
    s=1
    while [ "$s" -le "$GRAINES" ]; do
        echo "$cle,$s $FENETRE -s $s $*" >> "$tmp/jobs"
        s=$((s + 1))
    done
}

# S1 : route à une voie, anneau (densité N / L) et route ouverte (alpha).
for p in 0 0.2 0.5; do
    for N in 5 10 15 20 30 40 50 60 70 80 90; do
        config S1 "anneau_N$N" 0 "$p" 0 - - -L $L -A -N "$N" -p "$p"
    done
    for a in 0.1 0.2 0.3 0.4 0.6 0.8 1.0; do
        config S1 ouverte "$a" "$p" 0 - - -L $L -a "$a" -p "$p"
    done
done
# S3 : giratoire sans piétons.
for a in 0.1 0.2 0.3 0.4 0.6 0.8 1.0; do
    config S3 temoin "$a" 0.2 0 - - --giratoire --temoin -a "$a"
    config S3 priorite_anneau "$a" 0.2 0 - - --giratoire --priorite-anneau 1 -a "$a"
    config S3 tour_rabattement "$a" 0.2 0 - - --giratoire --sortie tour --rabattement 1 -a "$a"
    config S3 garantie "$a" 0.2 0 - - --giratoire --garantie 1 -a "$a"
done
# S4 : giratoire avec piétons.
for b in 0.05 0.15; do
    for a in 0.1 0.3 0.6 1.0; do
        G="--giratoire -a $a -b $b"
        config S4 temoin "$a" 0.2 "$b" - - $G --temoin
        config S4 garantie_af "$a" 0.2 "$b" - - $G --garantie 1 --antifamine 1
        config S4 tolerante_af "$a" 0.2 "$b" 0.01 3 $G --tolerante 1 --antifamine 1
        config S4 tolerante_af_c3 "$a" 0.2 "$b" 0.01 3 $G --tolerante 1 --antifamine 1 --regle-c3 1
    done
done
# S5 : G1 + G2 contre tolérante (epsilon, H).
G="--giratoire -a 0.6 -b 0.15"
config S5 garantie 0.6 0.2 0.15 - - $G --garantie 1
for e in 0.01 0.05 0.25; do
    for H in 1 3 5; do
        config S5 tolerante 0.6 0.2 0.15 "$e" "$H" $G --tolerante 1 --epsilon "$e" --horizon "$H"
    done
done

entete="scenario,config,alpha,p,beta,epsilon,H,graine,$("$BIN/campagne" --entete)"
echo "S1, S3, S4, S5 : $(wc -l < "$tmp/jobs") exécutions, $JOBS en parallèle"
# Une sortie par exécution : pas de lignes entremêlées, ordre des graines conservé.
mkdir "$tmp/res"
awk '{ printf "%06d %s\n", NR, $0 }' "$tmp/jobs" |
    BIN="$BIN" RES="$tmp/res" xargs -P "$JOBS" -L 1 sh -c '
        num=$1; cle=$2; shift 2
        ligne=$("$BIN/campagne" "$@") || { echo "échec : $cle $*" >&2; exit 255; }
        echo "$cle,$ligne" > "$RES/$num"' sh
cat "$tmp"/res/* > "$tmp/brut"
[ "$(wc -l < "$tmp/brut")" -eq "$(wc -l < "$tmp/jobs")" ] || { echo "erreur : lignes manquantes" >&2; exit 1; }
for sc in S1 S3 S4 S5; do
    f="$SORTIE/$(echo $sc | tr S s).csv"
    { echo "$entete"; grep "^$sc," "$tmp/brut"; } > "$f"
done

# S2 : ambulance, sans (-P 0) puis avec priorité ; agrégé par le programme de mesure.
echo "S2 : ambulance"
"$BIN/mesure_ambulance" "$GRAINES" > "$SORTIE/s2.csv"

# S6 : surcoût du système ; mêmes CSV exigés, aucun échec de fork.
echo "S6 : sim contre sim_proc"
echo "scenario,config,alpha,p,beta,epsilon,H,graine,temps_sim_s,temps_sim_proc_s,rapport,echecs_fork,identiques" > "$SORTIE/s6.csv"
mkdir "$tmp/seq" "$tmp/proc"
chrono() {
    debut=$(date +%s%N)
    "$@" > "$tmp/sortie.txt" || { echo "échec : $*" >&2; exit 1; }
    fin=$(date +%s%N)
    duree=$((fin - debut))
}
s6() {
    nom=$1 alpha=$2 beta=$3
    shift 3
    s=1
    while [ "$s" -le "$GRAINES" ]; do
        chrono "$BIN/sim" $FENETRE -s "$s" -o "$tmp/seq" "$@"; t1=$duree
        chrono "$BIN/sim_proc" $FENETRE -s "$s" -o "$tmp/proc" "$@"; t2=$duree
        echecs=$(sed -n 's/^echecs_fork=//p' "$tmp/sortie.txt")
        same=0
        cmp -s "$tmp/seq/trace.csv" "$tmp/proc/trace.csv" &&
            cmp -s "$tmp/seq/compteurs.csv" "$tmp/proc/compteurs.csv" && same=1
        awk -v k="S6,$nom,$alpha,0.2,$beta,-,-,$s" -v a="$t1" -v b="$t2" -v e="$echecs" -v i="$same" \
            'BEGIN { printf "%s,%.4f,%.4f,%.3f,%s,%s\n", k, a / 1e9, b / 1e9, b / a, e, i }' >> "$SORTIE/s6.csv"
        [ "$same" = 1 ] && [ "$echecs" = 0 ] || { echo "erreur : S6 $nom graine $s" >&2; exit 1; }
        s=$((s + 1))
    done
}
s6 route 0.5 0 -L 100 -a 0.5 -p 0.2
s6 giratoire 0.6 0 --giratoire --garantie 1 -a 0.6
s6 giratoire_pietons 0.6 0.15 --giratoire --garantie 1 --antifamine 1 -a 0.6 -b 0.15

# Résumé au format long : moyenne et écart-type (n - 1) par configuration et par métrique.
{
    echo "scenario,config,alpha,p,beta,epsilon,H,metrique,n,moyenne,ecart_type"
    for f in s1 s3 s4 s5 s6; do
        awk -F, 'NR == 1 { for (i = 9; i <= NF; i++) nom[i] = $i; nc = NF; next }
            { k = $1 FS $2 FS $3 FS $4 FS $5 FS $6 FS $7
              if (!(k in n)) ordre[++m] = k
              n[k]++
              for (i = 9; i <= NF; i++) { d = $i - moy[k, i]; moy[k, i] += d / n[k]; m2[k, i] += d * ($i - moy[k, i]) } }
            END { for (j = 1; j <= m; j++) for (i = 9; i <= nc; i++) { k = ordre[j]
                    printf "%s,%s,%d,%.6f,%.6f\n", k, nom[i], n[k], moy[k, i], (n[k] > 1 ? sqrt(m2[k, i] / (n[k] - 1)) : 0) } }' "$SORTIE/$f.csv"
    done
    # S2 est déjà agrégé sur les graines par mesure_ambulance.
    awk -F, '!/^#/ && $1 != "scenario" { printf "S2,%s,%s,%s,0,-,-,parcours,%s,%s,%s\n", $1, $2, $3, $7, $8, $9 }' "$SORTIE/s2.csv"
} > "$SORTIE/resume_campagne.csv"
echo "campagne ($GRAINES graines) : $SORTIE/resume_campagne.csv, $(($(wc -l < "$SORTIE/resume_campagne.csv") - 1)) lignes"
