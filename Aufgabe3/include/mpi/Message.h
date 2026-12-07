#ifndef VPS_MPI_MESSAGE_H
#define VPS_MPI_MESSAGE_H
#include <vector>

namespace golmpi {
// Die Tags ersetzen den Diskriminator der Nachrichten aus Aufgabe 2.
enum Tag { ASSIGN=1, READ=2, WRITE=3, STEP_BARRIER=4 };

// Bedeutung der vier Integer-Felder je nach MPI-Tag.
// Die Namen sind Indizes, keine zusaetzlichen Daten auf dem Netzwerk.
enum AssignmentField { X_BEGIN=0, X_END=1, BOARD_WIDTH=2, BOARD_HEIGHT=3 };
enum CellField { CELL_X=0, CELL_Y=1, CELL_STEP=2 };
enum BarrierField { BARRIER_STEP=0 };

struct Message {
    int fields[4] = {0, 0, 0, 0};
    unsigned char value = 0; // Zellzustand oder Ende der Simulation (0/1).
};

// Nur Serialisierung; keine Netzwerk-Abstraktionsschicht.
int capacity(bool packed);
int encode(const Message& m, std::vector<char>& buffer, bool packed);
Message decode(std::vector<char>& buffer, int n, bool packed);
}
#endif
