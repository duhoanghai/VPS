#ifndef TACO_CLIENT_H
#define TACO_CLIENT_H

#include <taco/taco.h>
#include "simulation/Slice.h"

// Ein verteiltes Client-Objekt. Es besitzt nur Arbeitsdaten für seinen
// Ausschnitt; das gesamte Spielfeld liegt im SharedBoard auf Knoten 0.
class TacoClient {
public:
    TacoClient(taco::ObjectPtr<SharedBoard> board, int width, int height,
               int firstRow, int rows);
    int step();

private:
    taco::ObjectPtr<SharedBoard> board_;
    SliceWorker worker_;
};

#endif
