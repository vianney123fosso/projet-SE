#!/usr/bin/env python3
"""Mesures sur l'anneau (D29) et sur le bouchon compact (décision E du 11/12).

PROVISOIRE : les critères de validation ne sont pas décidés (D5). Les paramètres de mesure
par défaut ci-dessous (L, densités, T, T0, graines) sont des choix de travail, pas des
valeurs validées. Le script ne trace aucune figure : il écrit des CSV dans donnees/.

  diagramme : débit J en fonction de la densité rho = N/L sur l'anneau.
              J = (passages(T) - passages(T0)) / (T - T0), passages comptés en x = 0.
  bouchon   : débit de sortie d'un bouchon compact (N véhicules à l'arrêt sur les cases
              0 à N - 1), compté dans la trace au point de mesure x_m = N - 1 + (L - N) // 2,
              à mi-chemin entre le front du bouchon et sa queue (anneau) ou la fin de route.
              Un véhicule passe x_m entre t - 1 et t si x(t-1) <= x_m < x(t) (position
              déroulée en anneau ; en route ouverte, une sortie compte si x(t-1) <= x_m).
              t_k = pas du k-ième passage, K = N // 2 ; débit = pente des moindres carrés
              du rang k en fonction de t_k, pour k = 1 à K. L'estimateur (K - 1) / (t_K - t_1)
              ne dépend que des deux bornes : à p = 0, où les passages suivent un motif
              périodique, il est biaisé si K - 1 n'est pas un multiple de la période (R40).
              La mesure n'est retenue que si ces K passages sont le fait de K véhicules
              distincts. Compter au front même surestimerait le débit (les véhicules y
              accélèrent encore) ; compter en x = 0 sur l'anneau tomberait sur la queue du
              bouchon.

Bibliothèque standard seulement (Python 3.10 ou plus). Lancer depuis n'importe où :
  python3 outils/mesures_anneau.py diagramme -p 0.3
  python3 outils/mesures_anneau.py bouchon -p 0 0.3 0.5
"""

import argparse
import csv
import os
import statistics
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIM = os.path.join(ROOT, "phase1_Route_et_Vehicules", "sim")
DEST = os.path.join(ROOT, "donnees", "anneau")


def run_sim(options, workdir):
    """Lance ./sim et renvoie (en-tête, lignes de compteurs.csv, chemin de trace.csv)."""
    cmd = [SIM, "-o", workdir] + [str(o) for o in options]
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
    with open(os.path.join(workdir, "compteurs.csv"), newline="") as f:
        header = f.readline().strip()
        rows = list(csv.DictReader(f))
    return header, rows, os.path.join(workdir, "trace.csv")


def diagramme(args):
    if args.T <= args.T0:
        sys.exit(f"erreur : -T ({args.T}) doit être strictement supérieur à --T0 ({args.T0})")
    if args.pas_N < 1:
        sys.exit(f"erreur : --pas-N ({args.pas_N}) doit valoir au moins 1")
    if args.graines < 1:
        sys.exit(f"erreur : --graines ({args.graines}) doit valoir au moins 1")
    os.makedirs(DEST, exist_ok=True)
    out_path = os.path.join(DEST, f"diagramme_p{args.p}.csv")
    with tempfile.TemporaryDirectory() as tmp, open(out_path, "w", newline="") as out:
        out.write(f"# mesures_anneau.py diagramme (PROVISOIRE, D5 non décidé) ; L={args.L} "
                  f"v_max={args.m} p={args.p} T={args.T} T0={args.T0} graines={args.graines}\n")
        w = csv.writer(out)
        w.writerow(["N", "rho", "J_moyen", "J_ecart_type", "J_par_graine"])
        for n in range(args.pas_N, args.L, args.pas_N):
            values = []
            for seed in range(1, args.graines + 1):
                _, rows, _ = run_sim(["-A", "-L", args.L, "-m", args.m, "-p", args.p, "-N", n,
                                      "-T", args.T, "-w", args.T0, "-s", seed], tmp)
                first, last = rows[0], rows[-1]
                assert int(first["t"]) == args.T0 and int(last["t"]) == args.T
                values.append((int(last["passages"]) - int(first["passages"])) / (args.T - args.T0))
            sd = statistics.stdev(values) if len(values) > 1 else 0.0
            w.writerow([n, f"{n / args.L:.4f}", f"{statistics.mean(values):.4f}", f"{sd:.4f}",
                        " ".join(f"{v:.4f}" for v in values)])
            print(f"rho = {n / args.L:.3f} : J = {statistics.mean(values):.4f} ± {sd:.4f}")
    print(f"écrit : {out_path}")


def crossings(trace_path, road_length, x_m, ring):
    """Liste (t, id) des passages du point x_m, dans l'ordre du temps."""
    by_t = {}
    with open(trace_path, newline="") as f:
        f.readline()
        for row in csv.DictReader(f):
            by_t.setdefault(int(row["t"]), {})[row["id"]] = int(row["x"])
    out = []
    times = sorted(by_t)
    for prev_t, t in zip(times, times[1:]):
        before, after = by_t[prev_t], by_t[t]
        for i, x0 in sorted(before.items(), key=lambda kv: int(kv[0])):
            if i in after:
                x1 = after[i]
                if ring:
                    x1 = x0 + (x1 - x0) % road_length
                if x0 <= x_m < x1:
                    out.append((t, i))
            elif not ring and x0 <= x_m:
                out.append((t, i))   # sorti de la route, donc passé par x_m
    return out


def outflow(times):
    """Débit : pente des moindres carrés du rang k du passage en fonction de son instant t_k."""
    return statistics.linear_regression(times, range(1, len(times) + 1)).slope


def bouchon(args):
    if args.N < 4:
        sys.exit("erreur : -N doit valoir au moins 4 (il faut K = N // 2 >= 2 passages)")
    if args.N >= args.L:
        sys.exit(f"erreur : -N ({args.N}) doit être strictement inférieur à -L ({args.L})")
    if args.graines < 1:
        sys.exit(f"erreur : --graines ({args.graines}) doit valoir au moins 1")
    os.makedirs(DEST, exist_ok=True)
    out_path = os.path.join(DEST, f"bouchon_{'anneau' if args.anneau else 'route'}.csv")
    k = args.N // 2
    x_m = args.N - 1 + (args.L - args.N) // 2
    with tempfile.TemporaryDirectory() as tmp, open(out_path, "w", newline="") as out:
        out.write(f"# mesures_anneau.py bouchon (PROVISOIRE, D5 non décidé) ; anneau={int(args.anneau)} "
                  f"L={args.L} N={args.N} K={k} x_m={x_m} v_max={args.m} T={args.T} graines={args.graines} "
                  f"; debit = pente des moindres carres\n")
        w = csv.writer(out)
        w.writerow(["p", "debit_moyen", "debit_ecart_type", "mesures_retenues", "debit_par_graine"])
        for p in args.p:
            values = []
            for seed in range(1, args.graines + 1):
                opts = ["-c", "bouchon", "-L", args.L, "-m", args.m, "-p", p, "-N", args.N,
                        "-T", args.T, "-s", seed]
                opts += ["-A"] if args.anneau else ["-a", "0"]
                _, _, trace = run_sim(opts, tmp)
                passes = crossings(trace, args.L, x_m, args.anneau)
                if len(passes) < k:
                    print(f"p = {p}, graine {seed} : {len(passes)} passages < K, T trop court", file=sys.stderr)
                    continue
                if len({i for _, i in passes[:k]}) < k:
                    print(f"p = {p}, graine {seed} : un véhicule a fait le tour, mesure écartée", file=sys.stderr)
                    continue
                values.append(outflow([t for t, _ in passes[:k]]))
            if not values:
                w.writerow([p, "", "", 0, ""])
                continue
            sd = statistics.stdev(values) if len(values) > 1 else 0.0
            w.writerow([p, f"{statistics.mean(values):.4f}", f"{sd:.4f}", len(values),
                        " ".join(f"{v:.4f}" for v in values)])
            print(f"p = {p} : débit de sortie = {statistics.mean(values):.4f} ± {sd:.4f} "
                  f"({len(values)} graines)")
    print(f"écrit : {out_path}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="mesure", required=True)

    d = sub.add_parser("diagramme")
    d.add_argument("-L", type=int, default=200)
    d.add_argument("-m", type=int, default=5)
    d.add_argument("-p", type=float, default=0.3)
    d.add_argument("-T", type=int, default=3000)
    d.add_argument("--T0", type=int, default=1000)
    d.add_argument("--pas-N", dest="pas_N", type=int, default=10)
    d.add_argument("--graines", type=int, default=5)
    d.set_defaults(func=diagramme)

    b = sub.add_parser("bouchon")
    b.add_argument("-p", type=float, nargs="+", default=[0.0, 0.3, 0.5])
    b.add_argument("-L", type=int, default=500)
    b.add_argument("-N", type=int, default=100)
    b.add_argument("-m", type=int, default=5)
    b.add_argument("-T", type=int, default=1000)
    b.add_argument("--graines", type=int, default=5)
    b.add_argument("--anneau", action="store_true")
    b.set_defaults(func=bouchon)

    args = parser.parse_args()
    if not os.access(SIM, os.X_OK):
        sys.exit(f"erreur : {SIM} absent, lancer make dans phase1_Route_et_Vehicules")
    args.func(args)


if __name__ == "__main__":
    main()
