mkdir -p scripts rapport/figures

cat << 'EOF' > scripts/generer_figures_rapport.py
#!/usr/bin/env python3
"""Génère les figures du rapport (S1 à S6) depuis donnees/campagne/resume_campagne.csv."""
import csv
import os
import re
import sys
import unicodedata
from pathlib import Path

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
except ImportError:
    sys.exit("Erreur : matplotlib manquant. Installe-le avec : pip install matplotlib (ou sudo apt install python3-matplotlib)")

CSV_PATH = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("donnees/campagne/resume_campagne.csv")
OUT_DIR = Path("rapport/figures")
OUT_DIR.mkdir(parents=True, exist_ok=True)

# Palette sobre cohérente avec la maquette du projet
INK = "#1D2226"
MUTED = "#56606A"
BLUE = "#2B5B84"
TEAL = "#3B7A57"
AMBER = "#B86E00"
RED = "#B3261E"
GRID = "#D5D9D4"

plt.rcParams.update({
    "font.size": 10,
    "axes.edgecolor": MUTED,
    "axes.labelcolor": INK,
    "xtick.color": INK,
    "ytick.color": INK,
    "text.color": INK,
    "figure.facecolor": "white",
    "axes.facecolor": "white",
    "savefig.dpi": 200,
    "savefig.bbox": "tight",
})


def norm(s: str) -> str:
    s = unicodedata.normalize("NFKD", str(s)).encode("ascii", "ignore").decode("ascii")
    return re.sub(r"[^a-z0-9]+", "_", s.lower()).strip("_")


def to_float(val):
    if val is None:
        return None
    s = str(val).strip().replace(",", ".").replace("%", "")
    if not s or s.lower() in {"na", "nan", "none", "-"}:
        return None
    try:
        return float(s)
    except ValueError:
        return None


def load_csv(path: Path):
    if not path.exists():
        sys.exit(f"Fichier introuvable : {path}")
    raw = path.read_text(encoding="utf-8", errors="replace")
    sample = "\n".join(raw.splitlines()[:10])
    try:
        dialect = csv.Sniffer().sniff(sample, delimiters=",;\t")
        delim = dialect.delimiter
    except csv.Error:
        delim = ";" if sample.count(";") > sample.count(",") else ","
    rows = []
    with path.open(encoding="utf-8", errors="replace", newline="") as f:
        reader = csv.DictReader(f, delimiter=delim)
        headers = [h for h in (reader.fieldnames or []) if h is not None]
        for r in reader:
            if any(str(v).strip() for v in r.values() if v is not None):
                rows.append({k: (v.strip() if isinstance(v, str) else "") for k, v in r.items() if k is not None})
    return headers, rows


def pick_col(headers, *patterns):
    norm_map = {h: norm(h) for h in headers}
    for pat in patterns:
        rx = re.compile(pat)
        for h, nh in norm_map.items():
            if rx.search(nh):
                return h
    return None


def filter_scenario(rows, scen_col, code):
    rx = re.compile(rf"(^|[^a-z0-9]){code.lower()}([^a-z0-9]|$)")
    res = []
    for r in rows:
        target = r.get(scen_col, "") if scen_col else " ".join(r.values())
        if rx.search(norm(target).replace("_", " ")):
            res.append(r)
    return res


def row_label(r, cols):
    parts = [r[c] for c in cols if c and r.get(c)]
    return " | ".join(parts) if parts else "?"


def style_ax(ax):
    ax.grid(axis="y", color=GRID, linestyle="--", linewidth=0.7, alpha=0.8)
    ax.set_axisbelow(True)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)


def save_fig(fig, name):
    out = OUT_DIR / name
    fig.savefig(out)
    plt.close(fig)
    print(f"  [OK] {out}")


def main():
    headers, rows = load_csv(CSV_PATH)
    print(f"CSV chargé : {CSV_PATH} ({len(rows)} lignes)")
    print(f"Colonnes détectées : {headers}")

    if "--inspect" in sys.argv:
        for i, r in enumerate(rows[:25], 1):
            print(f"{i:2d}: {r}")
        return

    c_scen = pick_col(headers, r"^scen", r"scenario", r"^id$", r"^cas")
    c_lbl = pick_col(headers, r"politique", r"config", r"variante", r"mode", r"label", r"nom", r"desc")
    c_alpha = pick_col(headers, r"^alpha$", r"alpha")
    c_dens = pick_col(headers, r"densite", r"rho", r"occup")
    c_debit = pick_col(headers, r"debit", r"sorties_par_pas", r"sorties", r"flux", r"throughput")
    c_debit_sd = pick_col(headers, r"(debit|sorties).*(sd|std|ecart)", r"ecart.*(debit|sorties)")
    c_vit = pick_col(headers, r"vitesse", r"speed", r"vmoy")
    c_perte = pick_col(headers, r"perte", r"rejet", r"loss")
    c_bloc = pick_col(headers, r"bloc", r"deadlock", r"interbloc")
    c_amb = pick_col(headers, r"amb.*(temps|duree|pas|moy)", r"temps.*amb", r"t_amb")
    c_amb_sd = pick_col(headers, r"amb.*(sd|std|ecart)", r"(sd|std|ecart).*amb")
    c_prio = pick_col(headers, r"prio", r"amb_prio", r"^-p$")
    c_eps = pick_col(headers, r"eps")
    c_h = pick_col(headers, r"^h$", r"horizon")
    c_time = pick_col(headers, r"temps_exec", r"duree_s", r"wall", r"elapsed", r"ms", r"sec", r"temps_s")
    c_bin = pick_col(headers, r"binaire", r"moteur", r"prog", r"version", r"exec")

    print("\nGénération des figures :")

    # --- S1 : Diagramme fondamental / Validation NaSch ---
    s1 = filter_scenario(rows, c_scen, "S1")
    x_col = c_dens or c_alpha or c_lbl
    if s1 and x_col and (c_debit or c_vit):
        xs = [to_float(r[x_col]) for r in s1]
        use_num_x = all(v is not None for v in xs)
        fig, ax1 = plt.subplots(figsize=(7.2, 4.2))
        style_ax(ax1)
        x_vals = xs if use_num_x else list(range(len(s1)))
        if c_debit:
            ys = [to_float(r[c_debit]) or 0.0 for r in s1]
            ax1.plot(x_vals, ys, marker="o", color=BLUE, linewidth=2, label="Débit")
            ax1.set_ylabel("Débit (véhicules / pas)", color=BLUE)
        if c_vit:
            ax2 = ax1.twinx()
            vs = [to_float(r[c_vit]) or 0.0 for r in s1]
            ax2.plot(x_vals, vs, marker="s", linestyle="--", color=AMBER, linewidth=1.8, label="Vitesse moyenne")
            ax2.set_ylabel("Vitesse moyenne (cellules / pas)", color=AMBER)
            ax2.spines["top"].set_visible(False)
        if not use_num_x:
            ax1.set_xticks(x_vals)
            ax1.set_xticklabels([row_label(r, [c_lbl, c_alpha]) for r in s1], rotation=20, ha="right")
        ax1.set_xlabel(x_col)
        ax1.set_title("S1 — Validation du socle NaSch (débit et vitesse)")
        save_fig(fig, "fig_s1_fondamental.png")
    else:
        print(f"  [SKIP] S1 ({len(s1)} lignes)")

    # --- S2 : Inversion de priorité / Ambulance (-k 2) ---
    s2 = filter_scenario(rows, c_scen, "S2")
    y_amb = c_amb or c_debit
    if s2 and y_amb:
        labels = [row_label(r, [c_lbl, c_prio, c_alpha]) for r in s2]
        vals = [to_float(r[y_amb]) or 0.0 for r in s2]
        errs = [to_float(r[c_amb_sd]) or 0.0 for r in s2] if c_amb_sd else None
        colors = [TEAL if ("1" in l or "avec" in l.lower() or "oui" in l.lower()) else RED for l in labels]
        fig, ax = plt.subplots(figsize=(7.5, 4.2))
        style_ax(ax)
        bars = ax.bar(range(len(s2)), vals, yerr=errs, capsize=4, color=colors, width=0.58, edgecolor=INK, linewidth=0.6)
        ax.set_xticks(range(len(s2)))
        ax.set_xticklabels(labels, rotation=22, ha="right")
        ax.set_ylabel("Temps moyen de traversée ambulance (pas)")
        ax.set_title("S2 — Temps de traversée ambulance : avec vs sans priorité")
        for b, v in zip(bars, vals):
            ax.text(b.get_x() + b.get_width() / 2, v, f"{v:.1f}", ha="center", va="bottom", fontsize=8.5)
        save_fig(fig, "fig_s2_ambulance.png")
    else:
        print(f"  [SKIP] S2 ({len(s2)} lignes)")

    # --- S3 & S4 : Giratoire (sans et avec piétons) ---
    s34 = filter_scenario(rows, c_scen, "S3") + filter_scenario(rows, c_scen, "S4")
    if s34 and c_debit:
        labels = [row_label(r, [c_scen, c_lbl, c_alpha]) for r in s34]
        vals = [to_float(r[c_debit]) or 0.0 for r in s34]
        errs = [to_float(r[c_debit_sd]) or 0.0 for r in s34] if c_debit_sd else None
        colors = []
        for l in labels:
            ll = l.lower()
            if "temoin" in ll or "aucun" in ll:
                colors.append(RED)
            elif "c3" in ll:
                colors.append(AMBER)
            elif "toler" in ll:
                colors.append(BLUE)
            else:
                colors.append(TEAL)
        fig, ax = plt.subplots(figsize=(8.6, max(4.2, 0.42 * len(s34) + 1.5)))
        ax.grid(axis="x", color=GRID, linestyle="--", linewidth=0.7)
        ax.set_axisbelow(True)
        ax.spines["top"].set_visible(False)
        ax.spines["right"].set_visible(False)
        y_pos = list(range(len(s34)))
        bars = ax.barh(y_pos, vals, xerr=errs, capsize=3, color=colors, edgecolor=INK, linewidth=0.6)
        ax.set_yticks(y_pos)
        ax.set_yticklabels(labels)
        ax.invert_yaxis()
        ax.set_xlabel("Débit moyen (sorties / pas)")
        ax.set_title("S3–S4 — Comparaison des politiques sur giratoire (sans et avec piétons)")
        for i, (b, v) in enumerate(zip(bars, vals)):
            extra = ""
            if c_bloc and (bv := to_float(s34[i].get(c_bloc))) is not None and bv > 0:
                extra += f"  [bloc: {bv:g}]"
            if c_perte and (pv := to_float(s34[i].get(c_perte))) is not None and pv > 0:
                extra += f"  [pertes: {pv:g}]"
            ax.text(v + 0.02, b.get_y() + b.get_height() / 2, f"{v:.2f}{extra}", va="center", fontsize=8.5)
        save_fig(fig, "fig_s3_s4_giratoire_politiques.png")
    else:
        print(f"  [SKIP] S3–S4 ({len(s34)} lignes)")

    # --- S5 : Compromis Garantie G1+G2 vs Tolérante (eps, H) ---
    s5 = filter_scenario(rows, c_scen, "S5")
    if s5 and c_debit:
        labels = [row_label(r, [c_lbl, c_eps, c_h]) for r in s5]
        vals = [to_float(r[c_debit]) or 0.0 for r in s5]
        colors = [TEAL if ("garant" in l.lower() or "g1" in l.lower()) else BLUE for l in labels]
        fig, ax = plt.subplots(figsize=(8.0, 4.4))
        style_ax(ax)
        bars = ax.bar(range(len(s5)), vals, color=colors, width=0.58, edgecolor=INK, linewidth=0.6)
        ax.set_xticks(range(len(s5)))
        ax.set_xticklabels(labels, rotation=24, ha="right")
        ax.set_ylabel("Débit moyen (sorties / pas)")
        ax.set_title("S5 — Politique Garantie (G1+G2) vs Tolérante (ε, H)")
        for i, (b, v) in enumerate(zip(bars, vals)):
            note = f"{v:.2f}"
            if c_bloc and (bv := to_float(s5[i].get(c_bloc))) is not None:
                note += f"\n(bloc {bv:g})"
            ax.text(b.get_x() + b.get_width() / 2, v, note, ha="center", va="bottom", fontsize=8)
        save_fig(fig, "fig_s5_compromis_tolerante.png")
    else:
        print(f"  [SKIP] S5 ({len(s5)} lignes)")

    # --- S6 : Surcoût sim vs sim_proc ---
    s6 = filter_scenario(rows, c_scen, "S6")
    y_t = c_time or c_debit
    if s6 and y_t:
        labels = [row_label(r, [c_bin, c_lbl, c_alpha]) for r in s6]
        vals = [to_float(r[y_t]) or 0.0 for r in s6]
        colors = [AMBER if "proc" in l.lower() else BLUE for l in labels]
        fig, ax = plt.subplots(figsize=(7.2, 4.2))
        style_ax(ax)
        bars = ax.bar(range(len(s6)), vals, color=colors, width=0.55, edgecolor=INK, linewidth=0.6)
        ax.set_xticks(range(len(s6)))
        ax.set_xticklabels(labels, rotation=20, ha="right")
        ax.set_ylabel(f"{y_t}")
        ax.set_title("S6 — Surcoût d'exécution : sim (monoprocessus) vs sim_proc (IPC)")
        for b, v in zip(bars, vals):
            ax.text(b.get_x() + b.get_width() / 2, v, f"{v:.2f}", ha="center", va="bottom", fontsize=8.5)
        save_fig(fig, "fig_s6_surcout_proc.png")
    else:
        print(f"  [SKIP] S6 ({len(s6)} lignes)")

    print("\nTerminé. Si une figure a été ignorée ([SKIP]), lance : python3 scripts/generer_figures_rapport.py --inspect")


if __name__ == "__main__":
    main()
EOF
chmod +x scripts/generer_figures_rapport.py
python3 scripts/generer_figures_rapport.py