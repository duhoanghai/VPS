#!/usr/bin/env python3
"""Echte TACO-Messungen: Rohwerte in CSV, Median je Messkonfiguration."""
import argparse
import csv
import os
import re
import shlex
import statistics
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--input", type=Path, action="append", default=[],
                    help="Vorgegebenes RLE-Board (mehrfach möglich)")
parser.add_argument("--sizes", nargs="*", default=["32x32", "128x128"],
                    help="Zufallsboards; --sizes ohne Werte = keine Zufallsboards")
parser.add_argument("--nodes", nargs="+", type=int, default=[3])
parser.add_argument("--clients", nargs="+", type=int, default=[1, 2, 4])
parser.add_argument("--steps", nargs="+", type=int, default=[10, 100])
parser.add_argument("--repeat", type=int, default=3)
parser.add_argument("--seed", type=int, default=42)
parser.add_argument("--placement", choices=["cyclic", "packed", "both"], default="both",
                    help="packed: alle Clients an Worker-Knoten 1")
parser.add_argument("--mpi-flags", default=os.environ.get("MPI_FLAGS", ""),
                    help="z.B. '--hostfile hostfile' (als --mpi-flags='...' angeben)")
parser.add_argument("--out", type=Path, default=Path("benchmark/run"))
parser.add_argument("--timeout", type=float, default=3600)
args = parser.parse_args()
if (args.repeat < 1 or args.timeout <= 0 or any(n < 2 for n in args.nodes)
        or any(c < 1 for c in args.clients) or any(s < 1 for s in args.steps)):
    parser.error("nodes >= 2; clients, steps, repeat und timeout > 0 erforderlich")

launcher = shlex.split(os.environ.get("MPI_LAUNCHER", "mpirun"))
mpi_flags = shlex.split(args.mpi_flags)
args.out.mkdir(parents=True, exist_ok=True)
if not args.input and not args.sizes:
    parser.error("Mindestens ein Board benötigt")


def execute(command):
    """Jeder Wert ist echte Ausgabe des erfolgreichen Programmlaufs."""
    print("+", shlex.join(map(str, command)), flush=True)
    p = subprocess.run(command, text=True, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, timeout=args.timeout)
    print(p.stdout, end="", flush=True)
    if p.returncode:
        raise RuntimeError(f"Programm fehlgeschlagen: {p.returncode}")
    match = re.search(r"^TIME_SECONDS=([0-9.]+)$", p.stdout, re.MULTILINE)
    if not match:
        raise RuntimeError("TIME_SECONDS nicht gefunden")
    return float(match.group(1)), p.stdout


cases = []
for i, path in enumerate(args.input):
    content = path.read_text()
    m = re.search(r"^\s*x\s*=\s*(\d+)\s*,\s*y\s*=\s*(\d+)", content, re.M)
    if not m:
        parser.error(f"Fehlender RLE-Header: {path}")
    w, h = map(int, m.groups())
    cases.append((f"input_{i}_{path.stem}", w, h, path.resolve()))

for size in args.sizes:
    match = re.fullmatch(r"([1-9]\d*)x([1-9]\d*)", size)
    if not match:
        parser.error(f"Ungültige Größe: {size}")
    w, h = map(int, match.groups())
    name = f"random_{w}x{h}_seed{args.seed}"
    path = args.out / (name + ".rle")
    execute(["bin/gol_local", "--width", str(w), "--height", str(h),
             "--seed", str(args.seed), "--steps", "0", "--output", str(path)])
    cases.append((name, w, h, path.resolve()))

fields = ["board", "width", "height", "steps", "nodes", "clients",
          "placement", "ranks", "repeat", "seconds"]
summaries = {}
with (args.out / "raw.csv").open("x", newline="") as raw, \
     (args.out / "commands.log").open("x") as log:
    writer = csv.DictWriter(raw, fieldnames=fields)
    writer.writeheader()
    for name, width, height, path in cases:
        for steps in args.steps:
            ref = args.out / f"{name}_{steps}_reference.rle"
            execute(["bin/gol_local", "--input", str(path), "--steps", str(steps),
                     "--output", str(ref)])
            for nodes in args.nodes:
                for clients in args.clients:
                    if clients > height:
                        print(f"Überspringe {clients} Clients bei Höhe {height}")
                        continue
                    modes = ["cyclic", "packed"] if args.placement == "both" else [args.placement]
                    seen = set()
                    for mode in modes:
                        ranks = (tuple(1 + i % (nodes - 1) for i in range(clients))
                                 if mode == "cyclic" else (1,) * clients)
                        if ranks in seen:  # identische Zuordnung nicht doppelt messen
                            continue
                        seen.add(ranks)
                        rank_arg = ",".join(map(str, ranks))
                        result = args.out / f"{name}_{steps}_{nodes}_{clients}_{mode}.rle"
                        key = (name, width, height, steps, nodes, clients, mode, rank_arg)
                        summaries[key] = []
                        for repeat in range(1, args.repeat + 1):
                            cmd = [*launcher, "-np", str(nodes), *mpi_flags, "bin/gol_taco",
                                   "--input", str(path), "--steps", str(steps),
                                   "--clients", str(clients), "--ranks", rank_arg,
                                   "--output", str(result)]
                            log.write("+ " + shlex.join(cmd) + "\n")
                            log.flush()
                            seconds, output = execute(cmd)
                            log.write(output + "\n")
                            log.flush()
                            if result.read_bytes() != ref.read_bytes():
                                raise RuntimeError(f"RLE-Ergebnis falsch: {name}, {key}")
                            writer.writerow(dict(zip(fields, (*key, repeat, seconds))))
                            raw.flush()
                            summaries[key].append(seconds)

with (args.out / "summary.csv").open("x", newline="") as f:
    writer = csv.writer(f)
    writer.writerow([*fields[:-2], "runs", "median_seconds", "min_seconds", "max_seconds"])
    for key, times in summaries.items():
        writer.writerow([*key, len(times), statistics.median(times), min(times), max(times)])
print("Messung erfolgreich; raw.csv, summary.csv und commands.log:", args.out)
