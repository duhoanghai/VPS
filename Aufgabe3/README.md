# VPS-I – Aufgabe 3: Game of Life mit MPI

## 1. Grundlage und Projektstruktur

Diese Version ist eigenständig. Der Ordner `Aufgabe3` kann an einem beliebigen Ort liegen; ein benachbarter Ordner `Aufgabe2` ist nicht erforderlich. Es gibt genau ein Makefile. Als Grundlage dienen die vorhandenen Dateien aus `duhoanghai/VPS`, Aufgabe 2 (Branch `main`), sowie die vorherige MPI-Lösung.

```text
Aufgabe3/
├── Makefile
├── README.md
├── include/
│   ├── board/          Board.h, LocalBoard.h (Aufgabe 2)
│   ├── io/             Rle.h (Aufgabe 2)
│   ├── simulation/     Life.h (Aufgabe 2)
│   └── mpi/            BoardServer.h, LifeClient.h, FieldRegion.h, Message.h, Options.h
├── src/
│   ├── main.cc         MPI-Initialisierung, SPMD-Rollen
│   ├── local.cc        lokale Referenz aus Aufgabe 2
│   ├── board/          LocalBoard.cc
│   ├── io/             Rle.cc
│   ├── simulation/     Life.cc
│   └── mpi/            BoardServer.cc, ServerRequests.cc,
│                       LifeClient.cc, ClientCells.cc,
│                       Message.cc, Options.cc
├── baseline/           Socket-Server und -Client aus Aufgabe 2, nur zum Vergleich
│   ├── include/        Network.h, BoardServer.h, LifeClient.h
│   └── src/            TCPNetwork.cc, UDPNetwork.cc, BoardServer.cc,
│                       LifeClient.cc, server.cc, client.cc
├── boards/glider.rle
├── tests/test_mpi.py
├── benchmark.py
└── hosts.example
```

Die Board-, RLE- und Life-Implementierungen behalten ihre bisherigen Algorithmen; die Formatierung und Variablennamen wurden lesbarer gestaltet. Die MPI-Version wurde aus der vorherigen Standalone-Version in kurze, fachlich benannte Methoden refaktoriert und deutsch kommentiert. Die Socket-Vergleichsversion wurde aus dem Code von Aufgabe 2 übernommen und in `baseline/` zusammengefasst (angepasste Header/Formatierung, gleiche Anfragen und Barrierenlogik). Sie wird nicht in die MPI-Anwendung eingebunden. Somit werden `IPNetwork`, `TCPNetwork` und `UDPNetwork` für die MPI-Kommunikation nicht verwendet, wie es das Aufgabenblatt verlangt.

## 2. Übersetzen und starten

Voraussetzungen: C++11-Compiler, MPI (z. B. Open MPI), Make und Python 3 (für Tests und Benchmark). Auf macOS gegebenenfalls `brew install open-mpi` ausführen.

```sh
cd Aufgabe3
make
```

`make` erstellt `bin/gol_mpi` und die lokale Referenz `bin/local` ausschließlich aus diesem Ordner. `make baseline` erstellt zusätzlich `bin/server` und `bin/client` für UDP/TCP. `make clean` entfernt alle Binaries.

### Teil 1: Homogene Systeme

```sh
mpirun -np 3 ./bin/gol_mpi --mode byte --width 4 --height 4 --seed 42 --steps 10 --output byte.rle
```

### Teil 2: Heterogene Systeme

```sh
mpirun -np 3 ./bin/gol_mpi --mode packed --width 4 --height 4 --seed 42 --steps 10 --output packed.rle
cmp byte.rle packed.rle
```

`-np 3` startet einen Server (Rank 0) und zwei Clients. `--input boards/glider.rle` lädt statt einer Zufallsbelegung eine Datei. `--steps` muss in der MPI-Version positiv und endlich sein. `--help` zeigt die Parameter.

## 3. Implementierung

### Lesereihenfolge des Codes

1. `src/main.cc`: MPI starten und zwischen Server und Client entscheiden.
2. `src/mpi/BoardServer.cc`: Spielfeld initialisieren, Bereiche verteilen und Anfragen empfangen (`run`, `sendAssignments`, `processRequests`).
3. `src/mpi/ServerRequests.cc`: READ und WRITE beantworten; an der Barriere auf alle Clients warten und die Boards tauschen (`handleRead`, `handleWrite`, `handleBarrier`, `completeStep`).
4. `src/mpi/LifeClient.cc`: Bereich empfangen, einen Schritt berechnen, Nachbarn zaehlen und auf die Barriere warten (`receiveAssignment`, `makeStep`, `countNeighbors`, `waitForNextStep`).
5. `src/mpi/ClientCells.cc`: direkte MPI-Aufrufe fuer einzelne Zellen (`readCell`, `writeCell`).
6. `src/mpi/Message.cc`: Nachrichten erzeugen sowie Byte- und Packed-Serialisierung getrennt implementieren. `FieldRegion.h` beschreibt die Feldzuweisung.

Die eigentliche Netzwerkkommunikation bleibt im Server- bzw. Client-Code sichtbar. Es gibt keine neue IPNetwork- oder MPI-Network-Klasse. Die alten Socket-Dateien in `baseline/` sind unveraendert gegenueber der vorherigen Standalone-Version und dienen nur der Laufzeitmessung.

### Technische Details

- **SPMD:** Alle Prozesse starten dieselbe ausführbare Datei. `main.cc` ruft `MPI_Init`, `MPI_Comm_rank`, `MPI_Comm_size` und am Ende `MPI_Finalize` auf. Die C-API wird in C++ verwendet.
- **BoardServer:** Rank 0 teilt die Spalten auf und verwaltet zwei Boards (Double Buffering). `MPI_ANY_SOURCE` und `MPI_ANY_TAG` ermöglichen die Bearbeitung beliebiger Anfragen. Die Feldgrenzen sind exklusiv, auch leere Bereiche sind möglich.
- **LifeClient:** Jeder andere Rank berechnet seinen Bereich, liest jede Nachbarzelle einzeln und schreibt die neue Zelle an den Server. Die Regeln B3/S23 und das toroidale Spielfeld bleiben wie in Aufgabe 2 erhalten.
- **Message:** Tags `ASSIGN`, `READ`, `WRITE` und `STEP_BARRIER` ersetzen den Diskriminator. Vier Integer-Felder und ein Statusbyte werden serialisiert. Symbolische Indizes verdeutlichen die Bedeutung je nach Tag. `MPI_Send` und `MPI_Recv` stehen direkt im Server- bzw. Client-Code; es gibt keine zusätzliche Netzwerkschnittstelle.
- **MPI_BYTE:** Native Bytefolge ohne Struktur-Padding; setzt kompatible Datentypen und Byteordnung voraus.
- **MPI_PACKED:** Die Puffergröße wird mit `MPI_Pack_size` ermittelt. `MPI_Pack`/`MPI_Unpack` verarbeiten `MPI_INT` und `MPI_UNSIGNED_CHAR`, übertragen mit `MPI_PACKED`. Die verwendete MPI-Implementierung muss heterogene Kommunikation unterstützen; ein echter Test auf unterschiedlichen Architekturen steht noch aus.
- **Barrierensynchronisation:** Alle Clients senden nach einem Schritt `STEP_BARRIER`. Erst wenn alle angekommen sind, tauscht der Server die Boards und gibt den nächsten Schritt frei. Die letzte Antwort signalisiert das Ende. `MPI_Barrier` synchronisiert zusätzlich den Anfang und das Ende der Simulation.
- **Zeitmessung:** `MPI_Wtime` misst auf Rank 0 von der Feldzuweisung nach dem initialen Barrier bis zur abschließenden Synchronisation. RLE-Ein-/Ausgabe und MPI-Prozessstart sind nicht enthalten. Die alte UDP/TCP-Zeit enthält hingegen die Client-Anmeldung und die Startverzögerung des Benchmark-Skripts (0,5 s). Diese unterschiedlichen Messgrenzen müssen bei der Interpretation genannt werden; insbesondere sind kleine Laufzeiten dadurch nicht unmittelbar vergleichbar.

## 4. Ergebnisprüfung

```sh
make test
```

Der Test vergleicht beide MPI-Modi bytegenau mit `bin/local` (zehn Testfälle: Glider, Zufallsbelegung, ungleich verteilte Spalten, mehr Clients als Spalten, 1x1-Feld und 100 Schritte). Bei zu wenigen lokalen MPI-Slots kann Open MPI mit `MPIEXEC_FLAGS=--oversubscribe make test` gestartet werden.

## 5. Laufzeitumgebung Hive / ants

Auf die Hive im Campusnetz oder über VPN per SSH anmelden. Beim ersten Login `setupUser` entsprechend Blatt 3 ausführen. Die verfügbaren Knoten (ant16–ant19, ant22–ant29) vorher mit anderen Gruppen abstimmen. Auf Hive kompilieren, damit die Binary zur Umgebung passt. Dateien und ausführbare Programme müssen unter denselben Pfaden auf den Knoten zugänglich sein.

```sh
make
mpirun -np 5 --hostfile hosts.example --map-by slot --rank-by slot \
    ./bin/gol_mpi --mode packed --width 4 --height 4 --seed 42 --steps 100 --output cluster.rle
```

## 6. Performancevergleich

Das Skript baut alle vier Varianten mit dem Makefile dieser Aufgabe. Es verwendet denselben RLE-Startzustand, dieselbe Schrittzahl, dieselbe Clientzahl und dieselben Rechner für UDP, TCP, MPI_BYTE und MPI_PACKED. Es vergleicht die Endzustände mit der lokalen Referenz, speichert Logs und schreibt gemessene Zeiten in `benchmark/results.csv`.

Lokaler Funktionstest (nicht der geforderte Clustervergleich):

```sh
python3 benchmark.py --clients 1 2 --steps 10 --repeats 1
```

Auf Hive (SSH-Zugang ohne interaktive Passwortabfrage und gemeinsames Dateisystem erforderlich):

```sh
python3 benchmark.py --hosts ant16 ant17 ant18 --clients 1 2 --steps 10 --repeats 1
```

Systematischer Vergleich (Knoten vorher abstimmen):

```sh
python3 benchmark.py --hosts ant16 ant17 ant18 ant19 ant22 \
    --clients 1 2 4 --steps 10 100 --repeats 3
```

Weitere Schrittzahlen, z. B. `--steps 10 100 1000 10000`, sind möglich, benötigen wegen der einzelnen Socket-Anfragen unter Umständen sehr viel Zeit. Bei Timeout die Logs prüfen und gegebenenfalls noch laufende entfernte Prozesse selbst beenden. Das Skript überschreibt die CSV bei einem neuen Lauf; separate Läufe mit `--out VERZEICHNIS` speichern. Port bei Konflikten mit `--port N` ändern. Für die Auswertung pro Konfiguration den Median der Wiederholungen und die Unterschiede zwischen den Kommunikationsarten angeben. Keine Laufzeitwerte ohne tatsächliche Messung eintragen.

## 7. Prüfstatus dieser Überarbeitung

- `bin/local`, `bin/server` und `bin/client` wurden unter Linux erfolgreich mit C++11 kompiliert. UDP und TCP wurden jeweils mit 2 Clients, 4x4, Seed 42 und 10 Schritten ausgeführt; beide Endzustände stimmen bytegenau mit der lokalen Referenz überein.
- Alle C++-Dateien der MPI-Anwendung und der lokalen Referenz bestanden die Syntaxprüfung mit `-Wall -Wextra -Werror -pedantic` (MPI-API-Deklarationen als temporäre Testhilfe).
- Ein zusätzlicher temporärer Test mit synchroner Nachrichtenübergabe und Barrieren zwischen Threads statt einer echten MPI-Installation prüfte beide Modi in fünf Konfigurationen (10/10 bestanden; inklusive 100 Schritte). Alle RLE-Ergebnisse entsprechen der lokalen Referenz. Dieser Test prüft die Anwendungslogik, nicht MPI-Transport, echte heterogene Datenrepräsentation oder Clusterleistung.
- Die Python-Skripte wurden auf Syntax geprüft. Die echte MPI-Integration muss nach dem Refactoring mit `make test` auf dem Mac oder Hive erneut getestet werden. Keine MPI-Installation im Prüfcontainer; keine echten heterogenen Rechner oder Hive/ants getestet. Temporäre MPI-Testhilfen sind nicht Teil des Archivs.
