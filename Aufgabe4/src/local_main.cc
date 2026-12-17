#include "simulation/Options.h"
#include "simulation/Life.h"
#include "io/Rle.h"
#include <chrono>
#include <exception>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <utility>

// Unabhängige lokale Version aus dem bisherigen Game of Life.
// Sie dient als Korrektheitsreferenz, nicht als Ersatz für TACO.
int main(int argc, char** argv) {
    try {
        const auto options = parseOptions(argc, argv);
        if (options.help) { printHelp(argv[0], false); return 0; }
        if (options.clients || !options.ranks.empty())
            throw std::invalid_argument("Lokale Referenz hat keine TACO-Clients");
        auto current = initialBoard(options);
        LocalBoard next(current.getWidth(), current.getHeight());

        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < options.steps; ++i) {
            simulateStep(current, next);
            std::swap(current, next);
            if (options.verbose)
                std::cout << "Zeitschritt " << i + 1 << " abgeschlossen\n";
        }
        const auto stop = std::chrono::steady_clock::now();
        saveRle(current, options.output);
        const double seconds = std::chrono::duration<double>(stop - start).count();
        std::cout << std::fixed << std::setprecision(9)
                  << "Lokal: " << options.steps << " Schritte, " << seconds
                  << " Sekunden, Ergebnis: " << options.output << '\n'
                  << "TIME_SECONDS=" << seconds << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Fehler: " << e.what() << '\n';
        return 1;
    }
}
