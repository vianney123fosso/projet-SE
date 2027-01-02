#!/usr/bin/env bash
set -euo pipefail

CAP_DIR="/tmp/captures"
OUT_DIR="rapport/figures"
mkdir -p "$CAP_DIR" "$OUT_DIR"

DEMO_PID=""
cleanup() {
  if [[ -n "$DEMO_PID" ]] && kill -0 "$DEMO_PID" 2>/dev/null; then
    kill "$DEMO_PID" 2>/dev/null || true
    wait "$DEMO_PID" 2>/dev/null || true
  fi
}
trap cleanup EXIT

latest_png() {
  ls -t "$CAP_DIR"/*.png 2>/dev/null | head -n 1 || true
}

wait_capture() {
  local target_name="$1"
  local instruction="$2"
  local before
  before="$(latest_png)"

  echo ""
  echo "============================================================"
  echo "Capture attendue : $OUT_DIR/$target_name"
  echo "Action : $instruction"
  echo " -> Fige au bon moment avec [Espace], puis appuie sur [F12]."
  echo " -> (Ou tape 's' + Entrée dans ce terminal pour passer.)"
  echo "============================================================"

  while true; do
    local now
    now="$(latest_png)"
    if [[ -n "$now" && "$now" != "$before" ]]; then
      sleep 0.3
      cp "$now" "$OUT_DIR/$target_name"
      echo "[OK] Enregistré : $OUT_DIR/$target_name (source : $now)"
      return 0
    fi
    if read -r -t 0.4 key; then
      if [[ "$key" == "s" || "$key" == "S" ]]; then
        echo "[PASSÉ] $target_name ignoré."
        return 0
      fi
    fi
  done
}

echo ">>> Lancement de make demo-soutenance (giratoire)..."
make demo-soutenance >/dev/null 2>&1 &
DEMO_PID=$!
sleep 2

wait_capture "cap_giratoire_fluide.png" \
  "Onglet 1 (Fluide G1+G2+AF) : attends que les 2 voies soient bien animées."

wait_capture "cap_giratoire_famine.png" \
  "Clique sur l'onglet 2 (Saturation / Famine) : attends que des files en famine apparaissent."

wait_capture "cap_giratoire_interblocage.png" \
  "Clique sur l'onglet 3 (Interblocage 40/40 Témoin) : attends le blocage rouge de l'anneau."

echo ""
echo ">>> Fermeture de la session giratoire..."
cleanup
DEMO_PID=""
sleep 1

echo ">>> Lancement de make demo-route2-amb (route 2 voies + ambulance)..."
make demo-route2-amb >/dev/null 2>&1 &
DEMO_PID=$!
sleep 2

wait_capture "cap_route2_ambulance.png" \
  "Clique sur 'Injecter ambulance' si besoin : capture une ambulance visible (gyrophare + cession de voie)."

cleanup
DEMO_PID=""

echo ""
echo "Captures prêtes dans $OUT_DIR :"
ls -lh "$OUT_DIR"/cap_*.png 2>/dev/null || echo "(aucune capture)"
