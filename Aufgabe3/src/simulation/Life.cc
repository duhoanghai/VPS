#include "simulation/Life.h"
#include <stdexcept>

void randomize(LocalBoard& board, std::mt19937& generator) {
    // Deterministische Startbelegung bei gleichem Seed und gleicher Bibliothek.
    std::bernoulli_distribution liveCell(0.25);

    for (size_t y = 0; y < board.getHeight(); ++y) {
        for (size_t x = 0; x < board.getWidth(); ++x) {
            board.setPos(x, y, liveCell(generator) ? alive : dead);
        }
    }
}

void simulateStep(const LocalBoard& from, LocalBoard& to) {
    if (&from == &to || from.getWidth() != to.getWidth() ||
        from.getHeight() != to.getHeight()) {
        throw std::invalid_argument("Invalid boards");
    }

    const size_t width = from.getWidth();
    const size_t height = from.getHeight();

    // Toroidales Spielfeld: die gegenueberliegenden Raender sind verbunden.
    for (size_t y = 0; y < height; ++y) {
        const size_t ys[] = {y == 0 ? height - 1 : y - 1,
                             y, y + 1 == height ? 0 : y + 1};

        for (size_t x = 0; x < width; ++x) {
            const size_t xs[] = {x == 0 ? width - 1 : x - 1,
                                 x, x + 1 == width ? 0 : x + 1};
            unsigned neighbors = 0;

            for (unsigned j = 0; j < 3; ++j) {
                for (unsigned i = 0; i < 3; ++i) {
                    if (i == 1 && j == 1) {
                        continue;
                    }
                    neighbors += (from.readPos(xs[i], ys[j]) == alive);
                }
            }

            // Alte Generation lesen, neue Generation schreiben (B3/S23).
            const bool lives = neighbors == 3 ||
                               (neighbors == 2 && from.readPos(x, y) == alive);
            to.setPos(x, y, lives ? alive : dead);
        }
    }
}
