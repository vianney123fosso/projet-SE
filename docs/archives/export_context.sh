cat << 'EOF' > /tmp/export_contexte_rapport.sh
#!/usr/bin/env bash
set -euo pipefail

OUT="/tmp/contexte_rapport_claude.md"
ROOT="$(pwd)"

section() {
  printf '\n\n---\n\n## %s\n\n' "$1" >> "$OUT"
}

dump_file() {
  local title="$1"
  local path="$2"
  local max_lines="${3:-0}"
  if [[ -f "$path" ]]; then
    printf '### `%s`\n\n```text\n' "$path" >> "$OUT"
    if [[ "$max_lines" -gt 0 ]]; then
      tail -n "$max_lines" "$path" >> "$OUT"
    else
      cat "$path" >> "$OUT"
    fi
    printf '\n```\n\n' >> "$OUT"
  fi
}

: > "$OUT"
cat << HDR >> "$OUT"
# Snapshot complet du projet SE (pour rédaction du rapport)

- Date d'export : $(date '+%Y-%m-%d %H:%M')
- Dépôt local : \`$ROOT\`
- Branche Git : \`$(git rev-parse --abbrev-ref HEAD 2>/dev/null || echo "N/A")\`
- Dernier commit : \`$(git rev-parse --short HEAD 2>/dev/null || echo "N/A")\`
HDR

section "1. État Git et avancement récent"
printf '### Derniers commits\n```text\n' >> "$OUT"
git log --oneline -n 25 2>/dev/null >> "$OUT" || true
printf '```\n\n### Fichiers modifiés non commités\n```text\n' >> "$OUT"
git status --short 2>/dev/null >> "$OUT" || true
printf '```\n' >> "$OUT"

section "2. Arborescence propre du dépôt"
printf '```text\n' >> "$OUT"
find . -maxdepth 3 \
  -not -path '*/.*' \
  -not -path './visu/raylib*' \
  -not -path './docs/archives*' \
  -not -path './essais*' \
  -not -path './donnees/campagne/*/*' \
  -not -name '*.o' \
  -not -name '*.obs' \
  | sort >> "$OUT"
printf '```\n\n### Volume de code (lignes C/H/SH)\n```text\n' >> "$OUT"
find include src visu tests scripts -maxdepth 3 -type f \( -name '*.c' -o -name '*.h' -o -name '*.sh' \) \
  -not -path 'visu/raylib*' 2>/dev/null | sort | xargs -r wc -l | tail -n 30 >> "$OUT"
printf '```\n' >> "$OUT"

section "3. Documentation de référence (SPEC, ETAT, code_critique, journal)"
for f in SPEC.md docs/SPEC.md ETAT.md docs/ETAT.md docs/code_critique.md; do
  dump_file "$f" "$f" 0
done
for f in journal.md docs/journal.md docs/journal_rapport.md; do
  dump_file "$f" "$f" 150
done

section "4. Interface CLI, constantes et protocoles IPC"
if [[ -x ./sim ]]; then
  printf '### Sortie de `./sim --help`\n```text\n' >> "$OUT"
  (./sim --help 2>&1 || true) >> "$OUT"
  printf '```\n\n' >> "$OUT"
fi
for f in include/config.h include/modele/sim.h include/obs/observ.h include/obs/cmdbus.h; do
  dump_file "$f" "$f" 0
done
if [[ -f makefile || -f Makefile ]]; then
  MF=$([[ -f makefile ]] && echo makefile || echo Makefile)
  printf '### Cibles du `%s`\n```text\n' "$MF" >> "$OUT"
  grep -E '^[a-zA-Z0-9_.-]+:' "$MF" >> "$OUT" || true
  printf '```\n' >> "$OUT"
fi

section "5. Protocole et résultats de la campagne de mesures (S1-S6)"
dump_file "Protocole campagne" "scripts/campagne_mesures.sh" 0
if [[ -d donnees/campagne ]]; then
  printf '### Fichiers dans `donnees/campagne/`\n```text\n' >> "$OUT"
  ls -lh donnees/campagne/ >> "$OUT"
  printf '```\n\n' >> "$OUT"
  for csv in donnees/campagne/resume*.csv donnees/campagne/synthese*.csv; do
    [[ -f "$csv" ]] && dump_file "$csv" "$csv" 0
  done
fi

section "6. Figures et captures disponibles"
printf '```text\n' >> "$OUT"
ls -lh rapport/figures/ 2>/dev/null || echo "(aucune figure dans rapport/figures/)"
ls -lh /tmp/captures/ 2>/dev/null || echo "(aucune capture dans /tmp/captures/)"
printf '```\n' >> "$OUT"

LINES=$(wc -l < "$OUT")
BYTES=$(wc -c < "$OUT")
TOKENS=$((BYTES / 4))
echo "OK : $OUT généré ($LINES lignes, $((BYTES / 1024)) Ko, ~${TOKENS} tokens)."
EOF
chmod +x /tmp/export_contexte_rapport.sh
/tmp/export_contexte_rapport.sh