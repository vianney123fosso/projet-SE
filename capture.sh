cat << 'EOF' > scripts/generer_figures_rapport.py
#!/usr/bin/env python3
"""Génère les 7 figures (S1-S6) et tableaux_synthese.md depuis resume_campagne.csv."""
import csv
import sys
from collections import defaultdict
from pathlib import Path

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
except ImportError as exc:
    sys.exit(f"Erreur matplotlib ({exc}). Lance avec : python3 -s scripts/generer_figures_rapport.py")

CSV_PATH = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("donnees/campagne/resume_campagne.csv")
OUT_DIR = Path("rapport/figures")
OUT_MD = Path("rapport/tableaux_synthese.md")
OUT_DIR.mkdir(parents=True, exist_ok=True)
OUT_MD.parent.mkdir(parents=True, exist_ok=True)

# Palette sobre cohérente avec la maquette du projet
INK = "#1D2226"
MUTED = "#56606A"
BLUE = "#2B5B84"
TEAL = "#2E7D5B"
AMBER = "#B86E00"
RED = "#B3261E"
PURPLE = "#6A4C93"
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
    "savefig.dpi": 220,
    "savefig.bbox": "tight",
})


def fnum(val):
    if val is None or val == "" or val == "-":
        return None
    return float(str(val).replace(",", "."))


def load_data(path):
    """Indexe les lignes par (scenario, config, alpha_f, p_f, beta_f, eps_f, H_f)[metrique] = (moy, sd, n)."""
    data = defaultdict(dict)
    raw_by_scen = defaultdict(list)
    with path.open(encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f):
            sc = r["scenario"].strip()
            cfg = r["config"].strip()
            key = (
                sc,
                cfg,
                fnum(r["alpha"]),
                fnum(r["p"]),
                fnum(r["beta"]),
                fnum(r["epsilon"]),
                fnum(r["H"]),
            )
            m = r["metrique"].strip()
            val = (fnum(r["moyenne"]), fnum(r["ecart_type"]), int(r["n"]))
            data[key][m] = val
            raw_by_scen[sc].append((key, m, val))
    return data, raw_by_scen


def style_ax(ax, grid_axis="y"):
    ax.grid(axis=grid_axis, color=GRID, linestyle="--", linewidth=0.7, alpha=0.85)
    ax.set_axisbelow(True)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)


def save_fig(fig, name):
    out = OUT_DIR / name
    fig.savefig(out)
    plt.close(fig)
    print(f"  [OK] {out}")


def get_points(data, sc, cfg=None, p=None, beta=None, eps=None, H=None):
    pts = []
    for key, metrics in data.items():
        k_sc, k_cfg, k_a, k_p, k_b, k_e, k_h = key
        if k_sc != sc:
            continue
        if cfg is not None and k_cfg != cfg:
            continue
        if p is not None and k_p != p:
            continue
        if beta is not None and k_b != beta:
            continue
        if eps is not None and k_e != eps:
            continue
        if H is not None and k_h != H:
            continue
        pts.append((key, metrics))
    return pts


def plot_s1(data):
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11.5, 4.3))
    p_styles = {
        0.0: (BLUE, "o", "p = 0,0"),
        0.2: (TEAL, "s", "p = 0,2"),
        0.5: (AMBER, "^", "p = 0,5"),
    }

    # Gauche : diagramme fondamental (anneau périodique)
    style_ax(ax1, "both")
    for p_val, (col, mk, lbl) in p_styles.items():
        pts = [
            (k, m) for k, m in get_points(data, "S1", p=p_val)
            if k[1].startswith("anneau_N") and "densite" in m and "flux" in m
        ]
        pts.sort(key=lambda item: item[1]["densite"][0])
        xs = [m["densite"][0] for _, m in pts]
        ys = [m["flux"][0] for _, m in pts]
        es = [m["flux"][1] for _, m in pts]
        ax1.errorbar(xs, ys, yerr=es, marker=mk, color=col, linewidth=1.8, capsize=3, label=lbl)
    ax1.set_xlabel("Densité ρ (véhicules / cellule)")
    ax1.set_ylabel("Flux moyen J (véhicules / pas)")
    ax1.set_title("S1a — Diagramme fondamental (anneau périodique)")
    ax1.legend(frameon=True, facecolor="white", edgecolor=GRID)

    # Droite : route ouverte (débit selon alpha)
    style_ax(ax2, "both")
    for p_val, (col, mk, lbl) in p_styles.items():
        pts = [
            (k, m) for k, m in get_points(data, "S1", cfg="ouverte", p=p_val)
            if "debit" in m
        ]
        pts.sort(key=lambda item: item[0][2])
        xs = [k[2] for k, _ in pts]
        ys = [m["debit"][0] for _, m in pts]
        es = [m["debit"][1] for _, m in pts]
        ax2.errorbar(xs, ys, yerr=es, marker=mk, color=col, linewidth=1.8, capsize=3, label=lbl)
    ax2.set_xlabel("Taux d'arrivée α")
    ax2.set_ylabel("Débit de sortie (véhicules / pas)")
    ax2.set_title("S1b — Route ouverte (saturation selon α et p)")
    ax2.legend(frameon=True, facecolor="white", edgecolor=GRID)

    fig.tight_layout()
    save_fig(fig, "fig_s1_fondamental.png")


def plot_s2(data):
    p_list = [0.0, 0.2, 0.5]
    fig, axes = plt.subplots(1, 3, figsize=(12.2, 4.1), sharey=True)
    for ax, p_val in zip(axes, p_list):
        style_ax(ax, "both")
        # Référence route vide
        vide_pts = get_points(data, "S2", cfg="vide", p=p_val)
        if vide_pts and "parcours" in vide_pts[0][1]:
            v_ref = vide_pts[0][1]["parcours"][0]
            ax.axhline(v_ref, color=MUTED, linestyle=":", linewidth=1.4, label=f"Route vide ({v_ref:.1f})")

        for cfg, col, mk, lbl in [
            ("sans_priorite", RED, "s", "Sans priorité"),
            ("avec_priorite", TEAL, "o", "Avec priorité"),
        ]:
            pts = get_points(data, "S2", cfg=cfg, p=p_val)
            pts.sort(key=lambda item: item[0][2])
            xs = [k[2] for k, _ in pts]
            ys = [m["parcours"][0] for _, m in pts]
            es = [m["parcours"][1] for _, m in pts]
            ax.errorbar(xs, ys, yerr=es, marker=mk, color=col, linewidth=1.9, capsize=3, label=lbl)

        ax.set_title(f"p = {p_val:.1f}".replace(".", ","))
        ax.set_xlabel("Taux d'arrivée α")
        if ax is axes[0]:
            ax.set_ylabel("Temps de parcours ambulance (pas)")
        ax.legend(fontsize=8.5, frameon=True, facecolor="white", edgecolor=GRID)

    fig.suptitle("S2 — Temps de traversée de l'ambulance sur route 2 voies (n = 30 graines)", y=1.02)
    fig.tight_layout()
    save_fig(fig, "fig_s2_ambulance.png")


def plot_s3(data):
    configs = [
        ("temoin", RED, "x", "Témoin (sans priorité)"),
        ("priorite_anneau", AMBER, "^", "Priorité anneau"),
        ("tour_rabattement", BLUE, "s", "Tour + rabattement"),
        ("garantie", TEAL, "o", "Garantie G1+G2"),
    ]
    panels = [
        ("debit", "Débit (sorties / pas)", "Débit de sortie"),
        ("taux_perte", "Taux de perte", "Pertes aux entrées"),
        ("pas_bloques", "Pas bloqués", "Blocage de l'anneau (pas bloqués)"),
        ("attente_max", "Attente max (pas)", "Pire attente véhicules"),
    ]
    fig, axes = plt.subplots(2, 2, figsize=(11.2, 7.6), sharex=True)
    for ax, (met, ylab, title) in zip(axes.flat, panels):
        style_ax(ax, "both")
        for cfg, col, mk, lbl in configs:
            pts = [p for p in get_points(data, "S3", cfg=cfg) if met in p[1]]
            pts.sort(key=lambda item: item[0][2])
            xs = [k[2] for k, _ in pts]
            ys = [m[met][0] for _, m in pts]
            es = [m[met][1] for _, m in pts]
            ax.errorbar(xs, ys, yerr=es, marker=mk, color=col, linewidth=1.8, capsize=3, label=lbl)
        ax.set_ylabel(ylab)
        ax.set_title(title)
        if ax in (axes[1, 0], axes[1, 1]):
            ax.set_xlabel("Taux d'arrivée α")
    axes[0, 0].legend(fontsize=8.8, frameon=True, facecolor="white", edgecolor=GRID)
    fig.suptitle("S3 — Giratoire sans piétons (p = 0,2 ; β = 0 ; n = 30 graines)", y=1.01)
    fig.tight_layout()
    save_fig(fig, "fig_s3_giratoire_politiques.png")


def plot_s4(data):
    configs = [
        ("temoin", RED, "x", "Témoin"),
        ("garantie_af", TEAL, "o", "G1+G2 + AF"),
        ("tolerante_af", BLUE, "s", "Tolérante + AF"),
        ("tolerante_af_c3", AMBER, "^", "Tolérante + AF + C3"),
    ]
    # Figure 4a : Débit et taux de perte pour beta = 0.05 et beta = 0.15
    fig, axes = plt.subplots(2, 2, figsize=(11.2, 7.4), sharex=True)
    for col_idx, b_val in enumerate([0.05, 0.15]):
        for row_idx, (met, ylab) in enumerate([
            ("debit", "Débit véhicules (sorties / pas)"),
            ("taux_perte", "Taux de perte véhicules"),
        ]):
            ax = axes[row_idx, col_idx]
            style_ax(ax, "both")
            for cfg, col, mk, lbl in configs:
                pts = [p for p in get_points(data, "S4", cfg=cfg, beta=b_val) if met in p[1]]
                pts.sort(key=lambda item: item[0][2])
                xs = [k[2] for k, _ in pts]
                ys = [m[met][0] for _, m in pts]
                es = [m[met][1] for _, m in pts]
                ax.errorbar(xs, ys, yerr=es, marker=mk, color=col, linewidth=1.8, capsize=3, label=lbl)
            if row_idx == 0:
                ax.set_title(f"Flux piétons β = {b_val:.2f}".replace(".", ","))
            if col_idx == 0:
                ax.set_ylabel(ylab)
            if row_idx == 1:
                ax.set_xlabel("Taux d'arrivée α")
    axes[0, 0].legend(fontsize=8.8, frameon=True, facecolor="white", edgecolor=GRID)
    fig.suptitle("S4 — Giratoire avec piétons : débit et pertes (p = 0,2 ; n = 30 graines)", y=1.01)
    fig.tight_layout()
    save_fig(fig, "fig_s4_giratoire_pietons.png")

    # Figure 4b : Famine et attentes (véhicules vs piétons) à beta = 0.15
    fig, axes = plt.subplots(1, 3, figsize=(12.5, 4.1), sharex=True)
    for ax, (met, ylab, title) in zip(axes, [
        ("attente_max", "Attente max véhicules (pas)", "Pire attente véhicules"),
        ("part_famine", "Part en famine", "Part de véhicules en famine"),
        ("attente_pietons", "Attente piétons (pas)", "Attente des piétons"),
    ]):
        style_ax(ax, "both")
        for cfg, col, mk, lbl in configs:
            pts = [p for p in get_points(data, "S4", cfg=cfg, beta=0.15) if met in p[1]]
            pts.sort(key=lambda item: item[0][2])
            xs = [k[2] for k, _ in pts]
            ys = [m[met][0] for _, m in pts]
            es = [m[met][1] for _, m in pts]
            ax.errorbar(xs, ys, yerr=es, marker=mk, color=col, linewidth=1.8, capsize=3, label=lbl)
        ax.set_xlabel("Taux d'arrivée α")
        ax.set_ylabel(ylab)
        ax.set_title(title)
    axes[0].legend(fontsize=8.5, frameon=True, facecolor="white", edgecolor=GRID)
    fig.suptitle("S4 — Analyse de la famine véhicules et piétons (β = 0,15 ; p = 0,2)", y=1.03)
    fig.tight_layout()
    save_fig(fig, "fig_s4_famine_et_attente.png")


def plot_s5(data):
    gar_pts = get_points(data, "S5", cfg="garantie")
    if not gar_pts:
        return
    gar = gar_pts[0][1]
    eps_styles = [
        (0.01, BLUE, "o", "Tolérante ε = 0,01"),
        (0.05, AMBER, "s", "Tolérante ε = 0,05"),
        (0.25, PURPLE, "^", "Tolérante ε = 0,25"),
    ]
    H_vals = [1.0, 3.0, 5.0]

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11.2, 4.3))
    for ax, met, ylab, title in [
        (ax1, "debit", "Débit moyen (sorties / pas)", "Débit selon (ε, H) vs Garantie"),
        (ax2, "attente_max", "Attente max véhicules (pas)", "Pire attente selon (ε, H) vs Garantie"),
    ]:
        style_ax(ax, "both")
        g_m, g_s, _ = gar[met]
        ax.axhline(g_m, color=TEAL, linestyle="--", linewidth=2.0, label=f"Garantie G1+G2 ({g_m:.2f})")
        ax.axhspan(g_m - g_s, g_m + g_s, color=TEAL, alpha=0.14)

        for eps_val, col, mk, lbl in eps_styles:
            ys, es, blocs = [], [], []
            for h_val in H_vals:
                pts = get_points(data, "S5", cfg="tolerante", eps=eps_val, H=h_val)
                if pts and met in pts[0][1]:
                    ys.append(pts[0][1][met][0])
                    es.append(pts[0][1][met][1])
                    blocs.append(pts[0][1].get("episodes_blocage", (0.0, 0.0, 0))[0])
                else:
                    ys.append(float("nan"))
                    es.append(0.0)
                    blocs.append(0.0)
            ax.errorbar(H_vals, ys, yerr=es, marker=mk, color=col, linewidth=1.8, capsize=3, label=lbl)
            if met == "debit":
                for h_val, y_val, b_val in zip(H_vals, ys, blocs):
                    if b_val > 0:
                        ax.annotate(f"bloc:{b_val:.1f}", (h_val, y_val), textcoords="offset points",
                                    xytext=(0, 7), ha="center", fontsize=7.5, color=RED)

        ax.set_xticks(H_vals)
        ax.set_xticklabels(["H = 1", "H = 3", "H = 5"])
        ax.set_xlabel("Horizon de tolérance H")
        ax.set_ylabel(ylab)
        ax.set_title(title)
        ax.legend(fontsize=8.5, frameon=True, facecolor="white", edgecolor=GRID)

    fig.suptitle("S5 — Compromis Garantie (G1+G2) vs Tolérante (α = 0,6 ; p = 0,2 ; β = 0,15 ; sans AF)", y=1.02)
    fig.tight_layout()
    save_fig(fig, "fig_s5_garantie_vs_tolerante.png")


def plot_s6(data):
    order = [
        ("route", "Route\n(α=0,5)"),
        ("giratoire", "Giratoire\n(α=0,6 ; β=0)"),
        ("giratoire_pietons", "Giratoire + piétons\n(α=0,6 ; β=0,15)"),
    ]
    labels, t_sim, sd_sim, t_proc, sd_proc, ratios, idents, forks = [], [], [], [], [], [], [], []
    for cfg, lbl in order:
        pts = get_points(data, "S6", cfg=cfg)
        if not pts:
            continue
        m = pts[0][1]
        labels.append(lbl)
        t_sim.append(m["temps_sim_s"][0])
        sd_sim.append(m["temps_sim_s"][1])
        t_proc.append(m["temps_sim_proc_s"][0])
        sd_proc.append(m["temps_sim_proc_s"][1])
        ratios.append(m["rapport"][0])
        idents.append(m["identiques"][0])
        forks.append(m["echecs_fork"][0])

    x = list(range(len(labels)))
    w = 0.34
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11.0, 4.3))

    style_ax(ax1, "y")
    b1 = ax1.bar([i - w / 2 for i in x], t_sim, width=w, yerr=sd_sim, capsize=3,
                 color=BLUE, edgecolor=INK, linewidth=0.6, label="sim (monoprocessus)")
    b2 = ax1.bar([i + w / 2 for i in x], t_proc, width=w, yerr=sd_proc, capsize=3,
                 color=AMBER, edgecolor=INK, linewidth=0.6, label="sim_proc (fork + tubes)")
    ax1.set_yscale("log")
    ax1.set_xticks(x)
    ax1.set_xticklabels(labels)
    ax1.set_ylabel("Temps d'exécution moyen (s, échelle log)")
    ax1.set_title("Temps d'exécution par run")
    ax1.legend(frameon=True, facecolor="white", edgecolor=GRID)
    for bars, vals in [(b1, t_sim), (b2, t_proc)]:
        for bar, v in zip(bars, vals):
            ax1.text(bar.get_x() + bar.get_width() / 2, v * 1.18, f"{v:.3f}s",
                     ha="center", va="bottom", fontsize=8.2)

    style_ax(ax2, "y")
    b3 = ax2.bar(x, ratios, width=0.5, color=TEAL, edgecolor=INK, linewidth=0.6)
    ax2.set_xticks(x)
    ax2.set_xticklabels(labels)
    ax2.set_ylabel("Facteur de ralentissement (sim_proc / sim)")
    ax2.set_title("Surcoût IPC (CSV identiques & 0 échec fork)")
    ax2.set_ylim(0, max(ratios) * 1.25)
    for bar, r_val, id_val, fk_val in zip(b3, ratios, idents, forks):
        ax2.text(bar.get_x() + bar.get_width() / 2, r_val + max(ratios) * 0.03,
                 f"×{r_val:.1f}\n(id:{id_val:.0%}, fork err:{fk_val:.0f})",
                 ha="center", va="bottom", fontsize=8.3)

    fig.suptitle("S6 — Comparaison architecture monoprocessus vs multiprocessus (n = 30 graines)", y=1.02)
    fig.tight_layout()
    save_fig(fig, "fig_s6_surcout_proc.png")


def fmt_ms(m, name, dec=3):
    if name not in m:
        return "-"
    v, s, _ = m[name]
    return f"{v:.{dec}f} ± {s:.{dec}f}"


def write_summary_md(data):
    lines = [
        "# Tableaux de synthèse de la campagne complète (`n = 30` graines)",
        "",
        "Source : `donnees/campagne/resume_campagne.csv` (généré automatiquement).",
        "",
        "## S2 — Temps de parcours ambulance sur route 2 voies (pas)",
        "| p | α | Vide | Sans priorité | Avec priorité | Gain (pas) |",
        "|---|---|---:|---:|---:|---:|",
    ]
    for p_val in [0.0, 0.2, 0.5]:
        v_pts = get_points(data, "S2", cfg="vide", p=p_val)
        v_str = fmt_ms(v_pts[0][1], "parcours", 2) if v_pts else "-"
        for a_val in [0.1, 0.3, 0.5, 0.7, 0.9]:
            sp = get_points(data, "S2", cfg="sans_priorite", p=p_val)
            ap = get_points(data, "S2", cfg="avec_priorite", p=p_val)
            sp_m = next((m for k, m in sp if k[2] == a_val), None)
            ap_m = next((m for k, m in ap if k[2] == a_val), None)
            if sp_m and ap_m:
                gain = sp_m["parcours"][0] - ap_m["parcours"][0]
                lines.append(
                    f"| {p_val:.1f} | {a_val:.1f} | {v_str} | {fmt_ms(sp_m, 'parcours', 2)} "
                    f"| {fmt_ms(ap_m, 'parcours', 2)} | {gain:+.2f} |"
                )

    lines += [
        "",
        "## S3 — Giratoire sans piétons (`p = 0.2`, `β = 0`)",
        "| α | Config | Débit (sort./pas) | Taux perte | Pas bloqués | Épisodes bloc. | Attente max |",
        "|---:|---|---:|---:|---:|---:|---:|",
    ]
    for a_val in [0.1, 0.2, 0.3, 0.4, 0.6, 0.8, 1.0]:
        for cfg in ["temoin", "priorite_anneau", "tour_rabattement", "garantie"]:
            pts = [m for k, m in get_points(data, "S3", cfg=cfg) if k[2] == a_val]
            if pts:
                m = pts[0]
                lines.append(
                    f"| {a_val:.1f} | {cfg} | {fmt_ms(m, 'debit', 3)} | {fmt_ms(m, 'taux_perte', 3)} "
                    f"| {fmt_ms(m, 'pas_bloques', 1)} | {fmt_ms(m, 'episodes_blocage', 2)} | {fmt_ms(m, 'attente_max', 1)} |"
                )

    lines += [
        "",
        "## S4 — Giratoire avec piétons (`p = 0.2`)",
        "| β | α | Config | Débit | Taux perte | Pas bloqués | Attente max véh. | Part famine | Attente piétons |",
        "|---:|---:|---|---:|---:|---:|---:|---:|---:|",
    ]
    for b_val in [0.05, 0.15]:
        for a_val in [0.1, 0.3, 0.6, 1.0]:
            for cfg in ["temoin", "garantie_af", "tolerante_af", "tolerante_af_c3"]:
                pts = [m for k, m in get_points(data, "S4", cfg=cfg, beta=b_val) if k[2] == a_val]
                if pts:
                    m = pts[0]
                    lines.append(
                        f"| {b_val:.2f} | {a_val:.1f} | {cfg} | {fmt_ms(m, 'debit', 3)} | {fmt_ms(m, 'taux_perte', 3)} "
                        f"| {fmt_ms(m, 'pas_bloques', 1)} | {fmt_ms(m, 'attente_max', 1)} "
                        f"| {fmt_ms(m, 'part_famine', 3)} | {fmt_ms(m, 'attente_pietons', 2)} |"
                    )

    lines += [
        "",
        "## S5 — Garantie (G1+G2) vs Tolérante (`α = 0.6`, `p = 0.2`, `β = 0.15`, sans AF)",
        "| Config | ε | H | Débit | Taux perte | Pas bloqués | Épisodes bloc. | Attente max |",
        "|---|---:|---:|---:|---:|---:|---:|---:|",
    ]
    s5_pts = sorted(get_points(data, "S5"), key=lambda item: (item[0][1], item[0][5] or -1, item[0][6] or -1))
    for k, m in s5_pts:
        eps_s = "-" if k[5] is None else f"{k[5]:.2f}"
        h_s = "-" if k[6] is None else f"{int(k[6])}"
        lines.append(
            f"| {k[1]} | {eps_s} | {h_s} | {fmt_ms(m, 'debit', 3)} | {fmt_ms(m, 'taux_perte', 3)} "
            f"| {fmt_ms(m, 'pas_bloques', 1)} | {fmt_ms(m, 'episodes_blocage', 2)} | {fmt_ms(m, 'attente_max', 1)} |"
        )

    lines += [
        "",
        "## S6 — Surcoût `sim` vs `sim_proc`",
        "| Config | `temps_sim_s` | `temps_sim_proc_s` | Rapport | Identiques | Échecs fork |",
        "|---|---:|---:|---:|---:|---:|",
    ]
    for cfg in ["route", "giratoire", "giratoire_pietons"]:
        pts = get_points(data, "S6", cfg=cfg)
        if pts:
            m = pts[0][1]
            lines.append(
                f"| {cfg} | {fmt_ms(m, 'temps_sim_s', 4)} | {fmt_ms(m, 'temps_sim_proc_s', 4)} "
                f"| {fmt_ms(m, 'rapport', 2)} | {fmt_ms(m, 'identiques', 2)} | {fmt_ms(m, 'echecs_fork', 2)} |"
            )

    OUT_MD.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"  [OK] {OUT_MD}")


def main():
    if not CSV_PATH.exists():
        sys.exit(f"Introuvable : {CSV_PATH}")
    data, _ = load_data(CSV_PATH)
    print(f"Données chargées : {len(data)} configurations uniques.")
    plot_s1(data)
    plot_s2(data)
    plot_s3(data)
    plot_s4(data)
    plot_s5(data)
    plot_s6(data)
    write_summary_md(data)
    print("Terminé.")


if __name__ == "__main__":
    main()
EOF
chmod +x scripts/generer_figures_rapport.py
python3 -s scripts/generer_figures_rapport.py