#ifndef VPS_MPI_MESSAGE_H
#define VPS_MPI_MESSAGE_H

#include "mpi/FieldRegion.h"
#include <vector>

namespace golmpi {

// Der MPI-Tag ersetzt den Diskriminator aus Aufgabe 2.
enum Tag { ASSIGN = 1, READ = 2, WRITE = 3, STEP_BARRIER = 4 };

// Alle Nachrichten enthalten vier Integer und ein Byte.
// Die Bedeutung der Integer ergibt sich aus dem MPI-Tag.
enum AssignmentField { X_BEGIN = 0, X_END = 1, BOARD_WIDTH = 2, BOARD_HEIGHT = 3 };
enum CellField { CELL_X = 0, CELL_Y = 1, CELL_STEP = 2 };
enum BarrierField { BARRIER_STEP = 0 };

struct Message {
    int fields[4] = {0, 0, 0, 0};
    unsigned char value = 0;

    // Hilfsfunktionen zum Erzeugen und Interpretieren von Nachrichten.
    // Keine MPI-Kommunikation: die Aufrufe bleiben in Server und Client.
    static Message assignment(const FieldRegion& region);
    static Message cell(int x, int y, int step, bool state = false);
    static Message barrier(int step, bool finished = false);
    FieldRegion assignedRegion() const;
};

// Ausschliesslich Serialisierung (keine Netzwerk-Abstraktionsschicht).
int capacity(bool packed);
int encode(const Message& message, std::vector<char>& buffer, bool packed);
Message decode(std::vector<char>& buffer, int length, bool packed);

} // namespace golmpi
#endif
