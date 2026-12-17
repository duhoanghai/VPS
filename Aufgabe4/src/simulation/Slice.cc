#include "simulation/Slice.h"
#include <stdexcept>

std::vector<Slice> splitRows(int height, int clients) {
    if (height <= 0 || clients <= 0 || clients > height)
        throw std::invalid_argument("Clients muessen zwischen 1 und Board-Hoehe liegen");

    // Auch nicht teilbare Höhen werden vollständig und möglichst gleich verteilt.
    std::vector<Slice> result;
    int first = 0;
    for (int i = 0; i < clients; ++i) {
        const int rows = height / clients + (i < height % clients ? 1 : 0);
        result.push_back({first, rows});
        first += rows;
    }
    return result;
}

SliceWorker::SliceWorker(int width, int height, Slice slice)
    : width_(width), height_(height), slice_(slice),
      words_(wordCount(width)),
      old_(width, static_cast<size_t>(slice.rows) + 2),
      next_(width, slice.rows) {
    if (width <= 0 || height <= 0 || slice.first < 0 || slice.rows <= 0 ||
        slice.first > height - slice.rows || slice.rows > 2147483645)
        throw std::invalid_argument("Ungueltiger Ausschnitt");
}

void SliceWorker::calculate() {
    // old_ enthält oben und unten die benötigten Halo-Zeilen.
    // Dadurch wird keine Zelle während einer Berechnung verändert.
    for (int y = 0; y < slice_.rows; ++y) {
        const int center = y + 1;
        for (int x = 0; x < width_; ++x) {
            const int left = (x == 0 ? width_ - 1 : x - 1);
            const int right = (x == width_ - 1 ? 0 : x + 1);
            const int xs[3] = {left, x, right};
            unsigned neighbors = 0;

            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = 0; dx < 3; ++dx)
                    if (dy != 0 || dx != 1)
                        neighbors += old_.readPos(xs[dx], center + dy) == alive;

            // Conway-Regel B3/S23: Geburt bei 3, Überleben bei 2 oder 3.
            const bool lives = neighbors == 3 ||
                (neighbors == 2 && old_.readPos(x, center) == alive);
            next_.setPos(x, y, lives ? alive : dead);
        }
    }
}
