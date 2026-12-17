#ifndef SLICE_H
#define SLICE_H

#include "simulation/SharedBoard.h"
#include <vector>

// Ein Client berechnet ein zusammenhängendes Intervall von Board-Zeilen.
struct Slice {
    int first;
    int rows;
};
std::vector<Slice> splitRows(int height, int clients);

// Die eigentliche Client-Berechnung kennt keinerlei TACO- oder MPI-API.
// Read und Write sind austauschbare Funktionen: lokal oder über RMI.
class SliceWorker {
public:
    SliceWorker(int width, int height, Slice slice);

    template<class Read, class Write>
    int step(Read read, Write write) {
        // Alte Generation: eigener Ausschnitt + eine Randzeile oben/unten.
        // Der Torus verbindet auch die erste und letzte globale Zeile.
        for (size_t local = 0; local < old_.getHeight(); ++local) {
            const long long y = static_cast<long long>(slice_.first)
                                + static_cast<long long>(local) - 1;
            const int global = static_cast<int>((y + height_) % height_);
            for (int w = 0; w < words_; ++w)
                unpackWord(old_, static_cast<int>(local), w, read(global, w));
        }

        calculate();

        // Nur den eigenen Ausschnitt schreiben (keine Überschneidungen).
        for (int y = 0; y < slice_.rows; ++y)
            for (int w = 0; w < words_; ++w)
                write(slice_.first + y, w, packWord(next_, y, w));

        return slice_.rows;  // Rückgabewert zur Future-Synchronisation
    }

private:
    void calculate();

    int width_;
    int height_;
    Slice slice_;
    int words_;
    LocalBoard old_;
    LocalBoard next_;
};
#endif
