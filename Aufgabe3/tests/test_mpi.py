#!/usr/bin/env python3
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

p = argparse.ArgumentParser()
p.add_argument('--base', default='../Aufgabe2')
a = p.parse_args()
root = Path(__file__).resolve().parents[1]
local = Path(a.base).resolve() / 'bin/local'
mpi = root / 'bin/gol_mpi'
launcher = shlex.split(os.environ.get('MPIEXEC', 'mpirun'))
flags = shlex.split(os.environ.get('MPIEXEC_FLAGS', ''))
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    pattern = tmp / 'glider.rle'
    pattern.write_text('x = 8, y = 8, rule = B3/S23\nbo$2bo$3o!\n')
    cases = [(['--input', str(pattern)], 4, 1),
             (['--width', '7', '--height', '5', '--seed', '42'], 10, 2),
             (['--width', '2', '--height', '3', '--seed', '17'], 3, 3),
             (['--width', '1', '--height', '1', '--seed', '1'], 2, 1)]
    for args, steps, clients in cases:
        common = args + ['--steps', str(steps)]
        expected = tmp / 'local.rle'
        subprocess.run([str(local), *common, '--output', str(expected)], check=True, timeout=60)
        for mode in ('byte', 'packed'):
            actual = tmp / (mode + '.rle')
            subprocess.run([*launcher, *flags, '-np', str(clients+1), str(mpi),
                            '--mode', mode, *common, '--output', str(actual)], check=True, timeout=120)
            if expected.read_bytes() != actual.read_bytes():
                raise AssertionError(f'Abweichung: {mode}, {clients} Clients, {common}')
            print(f'PASS {mode}: {clients} Clients, {steps} Schritte', flush=True)
