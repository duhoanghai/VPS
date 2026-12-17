# Performancevergleich (nach der Messung ausfüllen)

**Keine erfundenen Messwerte.** Die tatsächliche Laufzeit von TACO auf Hive
muss noch ermittelt werden. Dieses Dokument ist die Vorlage für die Abgabe.

## Versuchsaufbau

- Rechner / Hive-Knoten, CPU, Netzwerk, MPI- und TACO-Version:
- Compiler und Flags:
- Vorgegebenes RLE-Board (Dateiname und Abmessungen):
- Anzahl Prozesse, aktive Clients und Verteilung der Ranks auf physische Hosts:
- Steps: beispielsweise 10, 100, 1000 und 10000 (abhängig von Laufzeit).
- Weitere Board-Größen: z.B. 32x32, 128x128, 512x512.
- Mindestens drei Wiederholungen; Median, Minimum und Maximum.
- Gleicher RLE-Startzustand, gleiche B3/S23-Regel, Torus-Randbedingung.
- Gleiches Messintervall: vom Beginn der ersten bis zum Ende der letzten
  Generation einschließlich der Kommunikation, ohne Start/RLE-I/O.
  Falls die bisherigen Programme anders messen, deutlich kennzeichnen oder
  Messintervall dort anpassen, nicht direkt als identische Zeiten behandeln.

## Ergebnisse

Erzeuge CSV-Dateien mit scripts/benchmark.py. Trage die realen Zeiten der
früheren UDP-, TCP- und MPI-Implementierungen in vergleich.csv ein.
Nutze identische RLE-Boards und Parameter; vergleiche die Ergebnis-Boards.

| Verfahren | Board | Nodes/Clients | 10 | 100 | 1000 | 10000 |
|---|---|---|---:|---:|---:|---:|
| UDP | | | | | | |
| TCP | | | | | | |
| MPI | | | | | | |
| TACO | | | | | | |

Alle Zeiten in Sekunden. Leere Felder sind noch nicht gemessen.

## Auswertung (Hypothesen, erst mit Messwerten belegen)

1. Wie ändern sich die Zeiten bei mehr Steps und größeren Boards?
2. Hilft die Parallelisierung? Speedup = T(1 Client) / T(n Clients);
   Effizienz = Speedup / n. Verwende dieselbe Boardgröße und Step-Anzahl.
3. Vergleiche z.B. Ranks 1,2,1,2 (cyclic) mit 1,1,1,1 (packed).
   Mehr Prozesse sind nicht automatisch mehr physische Rechner.
4. TACO abstrahiert Nachrichten durch RMI, hat aber weiterhin
   Kommunikations- und Scheduling-Kosten. Das Board auf Knoten 0 kann
   zum Engpass werden. MPI mit Nachbaraustausch hat ein anderes
   Kommunikationsmuster; die Unterschiede nicht allein der API zuschreiben.
5. UDP und TCP haben andere Protokoll- und Synchronisationskosten.
   Prüfe, ob die konkreten Implementierungen und Timeouts die Zeiten prägen.
6. Bei kleinen Boards kann Overhead dominieren. Bei großen Boards kann
   die zusätzliche Rechenarbeit den Overhead teilweise ausgleichen.
   Prüfe diese Hypothesen anhand der gemessenen Werte.

## Abgabe-Checkliste

- [ ] Vorgegebenes Board auf Hive getestet und Ergebnis gegengeprüft.
- [ ] Unterschiedliche Board-Größen und Client-Anzahlen gemessen.
- [ ] Unterschiedliche Client-Verteilungen / physische Hosts getestet.
- [ ] UDP, TCP, MPI, TACO unter vergleichbaren Bedingungen verglichen.
- [ ] Konkrete Messergebnisse und Interpretation per Mail beigefügt.
