# VPS I - Aufgabe 4: Game of Life mit TACO

Eigenständiges C++-Projekt. Die Board-, RLE- und Life-Grundbausteine
stammen aus Aufgabe 1. Keine Abhängigkeit von den Makefiles aus Aufgabe 1-3.

## 1. Aufgabenstellung

Game of Life wird mit **TACO** (Topologies And COllections) als verteilte
Objektplattform umgesetzt. TACO nutzt MPI als Kommunikationsschicht,
aber unser Programm verwendet **keine expliziten MPI-Sende-/Empfangsbefehle**.

- Node 0 ist Server und kontrolliert den Simulationsablauf.
- Ein verteiltes SharedBoard liegt auf Node 0.
- Client-Objekte werden mit `taco::allocate` auf anderen Nodes erzeugt.
- Methodenaufrufe laufen über `ObjectPtr::call`, `invoke` und `apply`.
- Mit `Future<int>` wartet der Server auf alle Clients eines Zeitschritts.
- Keine Objektgruppen (`GroupOf`, `CollectionOf`), wie gefordert.

## 2. Aufbau

```text
Aufgabe4/
  Makefile
  README.md
  README_VI.md
  include/
    board/          Board und LocalBoard
    io/             RLE-Dateien
    simulation/     Life, SharedBoard, Slice und Options
    taco_life/      Schnittstellen für TacoClient und Coordinator
  src/
    board/          Speicher für einzelne Zellen
    io/             RLE einlesen und speichern
    simulation/     zentrale Board-Logik, Berechnung, CLI
    taco_life/      verteilte Client-Objekte, Ablaufsteuerung
    main.cc         taco::init(), Einstieg auf Node 0
    local_main.cc   unabhängige lokale Referenz
  boards/           Beispiel-RLE-Dateien
  tests/            lokale Tests + echter TACO-Integrationstest
  scripts/          Benchmark-Skript
  benchmark/        CSV- und Analysevorlage
```

## 3. So funktioniert ein Zeitschritt

```text
                     Node 0 (Server)
                SharedBoard: alt + neu
                      ^       |
                      | RMI   | RMI
                      |       v
          Node 1       Node 2       Node 3
          Client 0     Client 1     Client 2
          Zeilen 0-3   Zeilen 4-6   Zeilen 7-9
```

Beispiel: 10 Zeilen und 3 Clients ergeben Teilgrößen 4, 3, 3.

1. Server startet alle Clients mit asynchronem `apply(..., future)`.
2. Jeder Client liest über `invoke` seine Zeilen und die obere/untere
   Randzeile des **alten** Boards auf dem Server. Das Board ist toroidal
   (oben/unten und links/rechts sind verbunden).
3. Jeder Client berechnet seinen Ausschnitt anhand der Conway-Regel
   B3/S23. 64 Zustände werden zur Reduktion der RMI-Aufrufe in einem
   skalaren 64-Bit-Wert übertragen (keine STL-Vektoren per RMI).
4. Neue Zellen schreibt er über synchrone `call`-Aufrufe in seinen
   eigenen, disjunkten Bereich von `next` auf dem Server.
5. Der Server wartet auf alle Futures. Erst danach tauscht er die beiden
   Board-Puffer. Damit liest kein Client eine unfertige Generation.

Die 64-Bit-Verpackung ändert nicht die Lebensregeln; sie reduziert
die RMI-Aufrufe im Vergleich zu einem Methodenaufruf pro Zelle.
Der Server bleibt zentral: es werden keine Nachbar-Clients direkt
angesprochen und keine TACO-Objektgruppen benutzt.

## 4. Kompilieren auf Hive

Voraussetzungen: C++11-Compiler, MPI, TACO-Header des Lehrstuhls, Python 3
für Tests und Benchmarks. Das Aufgabenblatt nennt `/opt/taco/include`.

```bash
cd Aufgabe4
make
```

Falls euer Tutor einen anderen TACO-Pfad nennt:

```bash
make TACO_INCLUDE=/home/rrotta/taco-dev/include
```

Der Makefile nutzt `mpic++`, `-DTACO_MPI`, `-DTACO_UCONTEXT`,
`-D_XOPEN_SOURCE`, entsprechend Blatt 4 und Übungsfolien. Unter Linux
wird standardmäßig PIE deaktiviert, da TACO Funktionszeiger zwischen
Prozessen überträgt. Falls eure TACO-Beispielvorlage abweichende Flags
nutzt, können `TACO_FLAGS` und `TACO_PIE_FLAGS` überschrieben werden.
Werden Flags oder Header-Pfad geändert: zuerst `make clean`.

## 5. Ausführen (Hive)

```bash
# 3 MPI-/TACO-Knoten: 1 Server + 2 Worker-Clients
mpirun -np 3 ./bin/gol_taco --input boards/glider.rle \
  --steps 10 --clients 2 --output taco.rle --verbose

# Zufallsboard wie bisher
mpirun -np 3 ./bin/gol_taco --width 4 --height 4 \
  --seed 42 --steps 10 --clients 2 --output taco4.rle

# Mit Hostfile, wie in den Übungsfolien (eigenes Hostfile verwenden)
mpirun -np 3 --hostfile hostfile ./bin/gol_taco \
  --input boards/glider.rle --steps 100 --clients 2 --output taco100.rle

# 4 Client-Objekte auf 2 Worker-Ranks verteilt
mpirun -np 3 ./bin/gol_taco --width 128 --height 128 \
  --steps 100 --ranks 1,2,1,2 --output cyclic.rle

# Alle vier Client-Objekte auf einem Worker-Rank
mpirun -np 3 ./bin/gol_taco --width 128 --height 128 \
  --steps 100 --ranks 1,1,1,1 --output packed.rle
```

`-np` zählt TACO-Knoten (= MPI-Prozesse); mit Hostfile lassen sich
diese auf physische Hive-Rechner verteilen. `--clients` zählt verteilte
Objekte, nicht MPI-Prozesse. Standard: ein Client pro Worker-Rank
(höchstens so viele Clients wie Zeilen). Mehrere Clients auf demselben
Rank sind möglich. Rank 0 ist reserviert, außer bei einem Ein-Knoten-Lauf.

`--input` übernimmt Board-Dimensionen aus der RLE-Datei; alternativ
`--width`, `--height` und `--seed` verwenden. `--steps 0` speichert nur
den Startzustand. Die Ausgabe enthält `TIME_SECONDS=...`. Bei
Performance-Messungen **--verbose weglassen**.

## 6. Tests

Ohne TACO, z.B. auf einem Mac (C++-Compiler genügt):
```bash
make test
./bin/gol_local --input boards/glider.rle --steps 10 --output local.rle
```

Diese Tests prüfen die Conway-Regeln, Wrap-around, RLE, Word-Verpackung,
160 Kombinationen aus Board-Größen und Client-Anzahlen gegen die lokale
Referenz sowie die Client-Verteilung.

Mit TACO auf Hive:
```bash
make test-taco
# oder mit eigenem Hostfile:
MPI_FLAGS="--hostfile hostfile" TEST_NODES=3 make test-taco
```

Vergleich für einzelne Läufe:
```bash
./bin/gol_local --input boards/glider.rle --steps 10 --output local.rle
mpirun -np 3 ./bin/gol_taco --input boards/glider.rle --steps 10 --output taco.rle
cmp local.rle taco.rle && echo "PASS: identische Ergebnisse"
```

**Teststatus bei Erstellung:** Lokale Tests erfolgreich. Auf dem
Mac stehen die Hive-TACO-Header und Laufzeit nicht zur Verfügung;
Kompilierung und echter RMI-Integrationstest auf Hive sind noch offen.

## 7. Performance-Messungen

Zuerst das vom Lehrstuhl vorgegebene RLE-Board bereitstellen.
Die mitgelieferten Boards sind Beispiele; sie ersetzen nicht die Vorgabe.
Das Python-Skript misst echte TACO-Läufe, prüft Ergebnisse gegen
`gol_local` und speichert Rohdaten, Median und Logs.

```bash
make taco local
# Kurzer Test mit Beispielboard
python3 scripts/benchmark.py --input boards/glider.rle --sizes \
  --nodes 3 --clients 1 2 4 --steps 10 100 --repeat 3 \
  --out benchmark/glider_run

# Messmatrix (Pfad zum vorgegebenen Board und Hostfile anpassen)
python3 scripts/benchmark.py --input /pfad/zum/vorgegebenen.rle \
  --sizes 32x32 128x128 512x512 --nodes 2 3 5 --clients 1 2 4 \
  --steps 10 100 1000 10000 --repeat 3 \
  --mpi-flags="--hostfile hostfile" --out benchmark/hive_run
```

Die umfassende Matrix kann sehr lange dauern; zuerst kleine Fälle messen,
dann nach Bedarf erweitern. Pro Aufruf ein neues `--out`-Verzeichnis
wählen (CSV-Dateien werden nicht überschrieben).

Die Zeitmessung umfasst Simulation inklusive RMI und Synchronisation,
aber weder die Erzeugung der Objekte noch RLE-I/O.
Nutze `benchmark/vergleich.csv` und `benchmark/ANALYSE.md` für den
Vergleich mit UDP, TCP und MPI. Es wurden bewusst keine Hive-Werte
erfunden; Messwerte und konkrete Auswertung müssen mit der Abgabe per
Mail eingereicht werden.

## 8. Quellen

- Aufgabenblatt 4, VPS I, BTU Cottbus-Senftenberg.
- Übung 5, VPS I, Reinhardt Karnapke, insbesondere Folien 7-12.
- J. Nolte und R. Rotta: *A Tutorial Introduction to TACO*, 19.02.2014,
  insbesondere Abschnitte 1.1-1.6 und 2.1-2.4.
