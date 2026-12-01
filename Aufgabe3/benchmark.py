#!/usr/bin/env python3
"""Run from Aufgabe3 (on Hive for cluster benchmarks). Requires Open MPI and shared paths."""
import argparse
import csv
import os
from pathlib import Path
import re
import shlex
import subprocess
import time

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--hosts', nargs='+', help='Server host first, followed by one host per client; omit for local runs')
p.add_argument('--clients', nargs='+', type=int, default=[1, 2, 4])
p.add_argument('--steps', nargs='+', type=int, default=[10, 100])
p.add_argument('--repeats', type=int, default=3)
p.add_argument('--timeout', type=float, default=3600)
p.add_argument('--port', type=int, default=7654)
p.add_argument('--base', default='../Aufgabe2')
p.add_argument('--out', default='benchmark')
a = p.parse_args()
if min(a.clients+a.steps+[a.repeats]) < 1 or a.timeout <= 0 or not 1 <= a.port <= 65535:
    p.error('Positive clients, steps, repeats, timeout and valid port required')
if a.hosts and (len(a.hosts) <= max(a.clients) or len(set(a.hosts)) != len(a.hosts)):
    p.error('Supply distinct hosts: one server and at least max(clients) client hosts')
root = Path(__file__).resolve().parent
base = Path(a.base).resolve()
out = Path(a.out).resolve()
out.mkdir(parents=True, exist_ok=True)
launcher = shlex.split(os.environ.get('MPIEXEC', 'mpirun'))
flags = shlex.split(os.environ.get('MPIEXEC_FLAGS', ''))
subprocess.run(['make', '-C', str(base), 'all'], check=True)
subprocess.run(['make', '-C', str(root), f'BASE={base}'], check=True)
local, server, client = [base / 'bin' / x for x in ('local', 'server', 'client')]
mpi = root / 'bin/gol_mpi'

def on_host(host, cmd):
    cmd = list(map(str, cmd))
    return ['ssh', host, shlex.join(cmd)] if host else cmd

def run(cmd, log):
    with log.open('w') as f:
        subprocess.run(list(map(str, cmd)), stdout=f, stderr=subprocess.STDOUT,
                       timeout=a.timeout, check=True)
    return log.read_text()

def sockets(protocol, board, steps, clients, result, prefix):
    host = a.hosts[0] if a.hosts else None
    args = [server, '--protocol', protocol, '--port', a.port, '--clients', clients,
            '--input', board, '--steps', steps, '--output', result]
    processes, handles = [], []
    try:
        log = Path(str(prefix) + '_server.log')
        handles.append(log.open('w'))
        processes.append(subprocess.Popen(on_host(host, args), stdout=handles[-1], stderr=subprocess.STDOUT))
        # Aufgabe 2 times from before logon, so this launch delay is included.
        time.sleep(0.5)
        if processes[0].poll() is not None:
            raise RuntimeError(f'Server exited early; see {log}')
        for i in range(clients):
            peer = a.hosts[i+1] if a.hosts else None
            handles.append(Path(str(prefix) + f'_client{i}.log').open('w'))
            processes.append(subprocess.Popen(on_host(peer, [client, '--protocol', protocol,
                '--host', host or 'localhost', '--port', a.port]), stdout=handles[-1], stderr=subprocess.STDOUT))
        deadline = time.monotonic() + a.timeout
        while any(proc.poll() is None for proc in processes):
            if any(proc.poll() not in (0, None) for proc in processes):
                raise RuntimeError(f'{protocol} process failed; see {prefix} logs')
            if time.monotonic() >= deadline:
                raise TimeoutError(f'{protocol} timed out; see {prefix} logs')
            time.sleep(0.1)
        if any(proc.returncode for proc in processes):
            raise RuntimeError(f'{protocol} process failed; see {prefix} logs')
    finally:
        for proc in processes:
            if proc.poll() is None:
                proc.kill()
        for proc in processes:
            proc.wait()
        for f in handles:
            f.close()
    return log.read_text()

def seconds(text):
    match = re.search(r'Schritte,\s*([0-9.eE+\-]+)\s+Sekunden', text)
    if not match:
        raise ValueError('Timing missing in log')
    return float(match.group(1))

# Generate each initial board once so every protocol receives identical bytes.
boards = []
for w, h, seed in [(4, 4, 42), (8, 8, 17)]:
    board = out / f'initial_{w}x{h}_seed{seed}.rle'
    run([local, '--width', w, '--height', h, '--seed', seed, '--steps', 0, '--output', board],
        board.with_suffix('.log'))
    boards.append(board)
board = out / 'initial_glider.rle'
board.write_text('x = 8, y = 8, rule = B3/S23\nbo$2bo$3o!\n')
boards.append(board)
with (out / 'results.csv').open('w', newline='') as csvfile:
    writer = csv.writer(csvfile)
    writer.writerow(['board', 'steps', 'clients', 'repeat', 'protocol', 'seconds', 'correct', 'hosts'])
    csvfile.flush()
    for board in boards:
        for steps in a.steps:
            expected = out / f'{board.stem}_{steps}_local.rle'
            run([local, '--input', board, '--steps', steps, '--output', expected], expected.with_suffix('.log'))
            for clients in a.clients:
                mpi_flags = list(flags)
                hosts = a.hosts[:clients+1] if a.hosts else []
                if hosts:
                    hostfile = out / f'hosts_{clients}.txt'
                    hostfile.write_text(''.join(f'{h} slots=1\n' for h in hosts))
                    mpi_flags += ['--hostfile', str(hostfile), '--map-by', 'slot', '--rank-by', 'slot']
                for rep in range(1, a.repeats+1):
                    for protocol in ('udp', 'tcp', 'mpi-byte', 'mpi-packed'):
                        prefix = out / f'{board.stem}_{steps}_{clients}_{rep}_{protocol}'
                        result = prefix.with_suffix('.rle')
                        if result.exists():
                            result.unlink()
                        if protocol in ('udp', 'tcp'):
                            text = sockets(protocol, board, steps, clients, result, prefix)
                        else:
                            text = run([*launcher, *mpi_flags, '-np', clients+1, mpi, '--mode',
                                protocol.split('-')[1], '--input', board, '--steps', steps, '--output', result],
                                prefix.with_suffix('.log'))
                        correct = result.read_bytes() == expected.read_bytes()
                        elapsed = seconds(text)
                        writer.writerow([board.name, steps, clients, rep, protocol, elapsed, correct, ';'.join(hosts) or 'local'])
                        csvfile.flush()
                        print(f'{protocol}: {board.name}, {steps} Schritte, {clients} Clients, {elapsed:g}s, korrekt={correct}', flush=True)
                        if not correct:
                            raise RuntimeError(f'Abweichung: {result}')
