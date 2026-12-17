#!/usr/bin/env python3
"""Vergleich der echten TACO-RLE-Ergebnisse mit der lokalen Referenz."""
import os
import shlex
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
launcher = shlex.split(os.environ.get("MPI_LAUNCHER", "mpirun"))
mpi_flags = shlex.split(os.environ.get("MPI_FLAGS", ""))
nodes = int(os.environ.get("TEST_NODES", "3"))
if nodes < 2:
    raise SystemExit("TEST_NODES muss >= 2 sein")

cases = [
    (["--input", "boards/glider.rle"], 1, 4, [1]),
    (["--width", "65", "--height", "7", "--seed", "42"], 3, 10,
     [1 + i % (nodes - 1) for i in range(3)]),
    (["--width", "1", "--height", "1"], 1, 3, [1]),
    (["--width", "4", "--height", "5"], 2, 0, [1, nodes - 1]),
    (["--width", "130", "--height", "8"], 4, 20, [1] * 4),
]
with tempfile.TemporaryDirectory() as work:
    for index, (args, count, steps, ranks) in enumerate(cases, 1):
        a = Path(work) / "local.rle"
        b = Path(work) / "taco.rle"
        base = args + ["--steps", str(steps)]
        subprocess.run(["bin/gol_local", *base, "--output", str(a)], check=True)
        subprocess.run([*launcher, "-np", str(nodes), *mpi_flags,
                        "bin/gol_taco", *base, "--clients", str(count),
                        "--ranks", ",".join(map(str, ranks)), "--output", str(b)],
                       check=True, timeout=180)
        assert a.read_bytes() == b.read_bytes(), f"RLE-Ergebnis unterschiedlich (Fall {index})"
        print(f"PASS TACO-Integration {index}: {count} Clients, {steps} Schritte")
