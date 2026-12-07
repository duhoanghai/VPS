#include "io/Rle.h"
#include "simulation/Life.h"
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

struct LocalOptions {
    std::string input;
    std::string output = "local.rle";
    int steps = 10;
    int width = 20;
    int height = 20;
    unsigned seed = 42;
    bool help = false;
};

LocalOptions parseArguments(int argc, char** argv) {
    LocalOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--help" || argument == "-h") {
            options.help = true;
            return options;
        }
        if (i + 1 >= argc) {
            throw std::invalid_argument("Wert fehlt fuer " + argument);
        }
        const std::string value = argv[++i];

        if (argument == "--input") {
            options.input = value;
        } else if (argument == "--output") {
            options.output = value;
        } else if (argument == "--steps") {
            options.steps = std::stoi(value);
        } else if (argument == "--width") {
            options.width = std::stoi(value);
        } else if (argument == "--height") {
            options.height = std::stoi(value);
        } else if (argument == "--seed") {
            options.seed = static_cast<unsigned>(std::stoul(value));
        } else {
            throw std::invalid_argument("Unbekanntes Argument: " + argument);
        }
    }

    // Null Schritte sind fuer die Erzeugung einer Startbelegung erlaubt.
    if (options.steps < 0 || options.width < 1 || options.height < 1) {
        throw std::invalid_argument("Ungueltige Parameter");
    }
    return options;
}

LocalBoard createBoard(const LocalOptions& options) {
    if (!options.input.empty()) {
        return loadRle(options.input);
    }
    LocalBoard board(options.width, options.height);
    std::mt19937 generator(options.seed);
    randomize(board, generator);
    return board;
}

} // namespace

int main(int argc, char** argv) {
    try {
        const LocalOptions options = parseArguments(argc, argv);
        if (options.help) {
            std::cout << "Usage: bin/local [--input PATH] [--output PATH] "
                      << "[--steps N] [--width W] [--height H] [--seed N]\n";
            return 0;
        }

        LocalBoard board = createBoard(options);
        LocalBoard next(board.getWidth(), board.getHeight());
        LocalBoard* from = &board;
        LocalBoard* to = &next;

        // Lokale Referenz ohne Netzwerk; beide MPI-Modi werden damit verglichen.
        const auto startTime = std::chrono::steady_clock::now();
        for (int step = 0; step < options.steps; ++step) {
            simulateStep(*from, *to);
            std::swap(from, to);
        }
        const auto endTime = std::chrono::steady_clock::now();
        const std::chrono::duration<double> elapsed = endTime - startTime;

        saveRle(*from, options.output);
        std::cout << "Lokal: " << options.steps << " Schritte, "
                  << elapsed.count() << " Sekunden, Ergebnis: "
                  << options.output << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Fehler: " << error.what() << '\n';
        return 1;
    }
}
