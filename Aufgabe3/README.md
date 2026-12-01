# VPS-I – Aufgabe 3: Game of Life mit MPI

## Grundlage

Aufgabe 3 verwendet die vorhandenen Klassen `Board`, `LocalBoard` sowie die RLE- und Life-Funktionen aus `../Aufgabe2` (Repository `duhoanghai/VPS`, Branch `main`). Diese Dateien werden nicht geändert. Die Netzwerkklassen `IPNetwork`, `UDPNetwork` und `TCPNetwork` werden für die MPI-Version nicht verwendet. Das alte Programm bleibt für den Performancevergleich erhalten.

## Übersetzen und starten

Voraussetzungen: C++11, MPI (z. B. Open MPI), GNU Make, Python 3 (für Tests und Benchmark). Auf macOS gegebenenfalls `brew install open-mpi` ausführen.

Den Ordner `Aufgabe3` neben `Aufgabe2` ablegen:

```text
VPS/
├── Aufgabe1/
├── Aufgabe2/
└── Aufgabe3/
    ├── Makefile
    ├── README.md
    ├── src/mpi_life.cc
    ├── tests/test_mpi.py
    ├── hosts.example
    └── benchmark.py
```

```sh
cd Aufgabe3
make
mpirun -np 3 ./bin/gol_mpi --mode byte --width 4 --height 4 --seed 42 --steps 10 --output byte.rle
mpirun -np 3 ./bin/gol_mpi --mode packed --width 4 --height 4 --seed 42 --steps 10 --output packed.rle
cmp byte.rle packed.rle
```

`-np 3` bedeutet einen Server und zwei Clients. Die Anzahl der Clients ergibt sich aus der Größe von `MPI_COMM_WORLD` minus eins. `--input DATEI` liest eine RLE-Datei statt einer Zufallsbelegung. Anders als beim alten Server ist `--steps` hier auf positive, endliche Werte beschränkt. `--help` zeigt die Parameter.

## Implementierung

- **SPMD:** Alle Prozesse starten dasselbe Programm. Rank 0 ist der Board-Server; alle anderen Ranks sind Clients. Initialisierung und Abschluss erfolgen mit `MPI_Init` und `MPI_Finalize` (C-API von MPI in C++, keine veralteten MPI-C++-Bindings).
- **Feldaufteilung:** Wie in Aufgabe 2 werden die Spalten über die Clients aufgeteilt; Grenzen sind exklusiv. Der Server verwaltet zwei Boards (aktueller und nächster Zustand). Clients lesen die Nachbarn und die aktuelle Zelle einzeln, berechnen B3/S23 und schreiben den neuen Zustand. Das Feld ist toroidal wie in Aufgabe 2.
- **Kommunikation:** Blockierende `MPI_Send`/`MPI_Recv` direkt im Client- und Server-Code. `MPI_ANY_SOURCE` und `MPI_ANY_TAG` ermöglichen die Bearbeitung beliebiger Anfragen am Server. Die MPI-Tags `ASSIGN`, `READ`, `WRITE` und `STEP_BARRIER` ersetzen den Nachrichten-Diskriminator. Ranks ersetzen Client-IDs/Adressen; kein UDP-Timeout und kein TCP-Polling.
- **Teil 1 (`--mode byte`):** Die vier Integer-Felder und ein Statusbyte werden unverändert als native Bytefolge übertragen (`MPI_BYTE`). Voraussetzung ist ein kompatibles Datenformat auf allen Prozessen.
- **Teil 2 (`--mode packed`):** `MPI_Pack_size` bestimmt die Puffergröße. Integer-Felder und Statusbyte werden mit ihren MPI-Datentypen (`MPI_INT`, `MPI_UNSIGNED_CHAR`) über `MPI_Pack`/`MPI_Unpack` serialisiert und als `MPI_PACKED` übertragen. `MPI_Get_count` liefert die tatsächliche Nachrichtenlänge. Die MPI-Implementierung muss heterogene Kommunikation unterstützen; ein echter heterogener Test ist noch erforderlich.
- **Barrierensynchronisation:** Nach einem Zeitschritt sendet jeder Client `STEP_BARRIER`. Der Server wartet auf alle Clients, tauscht die beiden Boards und sendet anschließend die Freigabe. Zu Beginn/Ende synchronisiert `MPI_Barrier` alle Prozesse. Die letzte Antwort signalisiert das Ende der Simulation.
- **Zeitmessung:** `MPI_Wtime` auf Rank 0 misst die Zeit von der Feldzuweisung nach dem initialen MPI-Barrier bis zur abschließenden Synchronisation. RLE-Ein-/Ausgabe und MPI-Prozessstart sind nicht enthalten. Die alte UDP/TCP-Zeit enthält hingegen das Warten auf die Client-Anmeldung; die Startverzögerung des Benchmark-Skripts ist daher dort enthalten. Dieser Unterschied ist bei der Interpretation anzugeben.

## Ergebnisprüfung

```sh
make test
```

Der Test vergleicht beide MPI-Modi bytegenau mit `Aufgabe2/bin/local`: Glider, deterministische Zufallsbelegung, ungleichmäßig verteilte Spalten, mehr Clients als Spalten und ein 1x1-Feld. Bei Bedarf für lokale Open-MPI-Tests mit zu wenigen Slots:

```sh
MPIEXEC_FLAGS=--oversubscribe make test
```

## Laufzeitumgebung Hive / ants

Auf die Hive im Campusnetz oder über VPN per SSH anmelden; beim ersten Login `setupUser` entsprechend Blatt 3 ausführen. Die verfügbaren Knoten (ant16–ant19, ant22–ant29) vorher mit anderen Gruppen abstimmen. Beispiel `hosts.example` enthält fünf Knoten mit jeweils einem Slot. Auf der Hive kompilieren, damit die Binary zur Umgebung passt. Dateien und ausführbare Programme müssen unter denselben Pfaden auf den Knoten zugänglich sein.

```sh
make
mpirun -np 5 --hostfile hosts.example --map-by slot --rank-by slot \
    ./bin/gol_mpi --mode packed --width 4 --height 4 --seed 42 --steps 100 --output cluster.rle
```

## Performancevergleich

Das Skript verwendet denselben Startzustand, dieselbe Schrittzahl, dieselbe Clientzahl und dieselben Rechner für UDP, TCP, MPI_BYTE und MPI_PACKED. Es vergleicht die Endzustände mit der lokalen Referenz, speichert Logs und schreibt gemessene Zeiten in `benchmark/results.csv`. Es setzt Open MPI, SSH-Zugang ohne interaktive Passwortabfrage und ein gemeinsames Dateisystem voraus. Der erste angegebene Knoten ist der Server; die übrigen sind Clients. Für einen ersten Test:

```sh
python3 benchmark.py --hosts ant16 ant17 ant18 --clients 1 2 --steps 10 --repeats 1
```

Für systematischen Vergleich:

```sh
python3 benchmark.py --hosts ant16 ant17 ant18 ant19 ant22 \
    --clients 1 2 4 --steps 10 100 --repeats 3
```

Weitere Schrittzahlen, z. B. `--steps 10 100 1000 10000`, sind möglich, können wegen der vielen einzelnen Anfragen in UDP/TCP aber sehr lange dauern. Lokal ohne `--hosts` ist ein Funktionstest möglich, ersetzt jedoch nicht den geforderten Clustervergleich. Bei Timeout die Logs prüfen und gegebenenfalls noch laufende entfernte Prozesse selbst beenden. Das Skript überschreibt die CSV bei einem neuen Lauf; separate Läufe mit `--out VERZEICHNIS` speichern. Port bei Konflikten mit `--port N` ändern.

Für die Auswertung pro Konfiguration den Median der Wiederholungen und die Unterschiede zwischen UDP, TCP, MPI_BYTE und MPI_PACKED angeben. Speedup beispielsweise `T_TCP / T_MPI`. Keine Laufzeitwerte ohne tatsächliche Messung eintragen.

## Prüfstatus

Die Quellcode-Anpassung basiert auf den gelesenen Dateien von Aufgabe 2. Die Tests und das Benchmark-Skript sind vorbereitet; eine echte MPI-Kompilierung, die Ausführung der Mehrprozess-Tests, die heterogene Ausführung sowie die Messungen auf Hive/ants sind noch nicht verifiziert.
