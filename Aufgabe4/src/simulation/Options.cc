#include "simulation/Options.h"
#include "io/Rle.h"
#include "simulation/Life.h"
#include <algorithm>
#include <climits>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>

namespace {
unsigned long long number(const std::string& value, unsigned long long max) {
    if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
        throw std::invalid_argument("Keine nichtnegative Ganzzahl: " + value);
    const auto n = std::stoull(value);
    if (n > max) throw std::invalid_argument("Zahl zu gross: " + value);
    return n;
}
int integer(const std::string& value, bool allowZero = false) {
    int n = static_cast<int>(number(value, INT_MAX));
    if (!allowZero && n == 0) throw std::invalid_argument("Wert muss positiv sein");
    return n;
}
}

Options parseOptions(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { o.help = true; continue; }
        if (arg == "--verbose") { o.verbose = true; continue; }
        if (i + 1 == argc) throw std::invalid_argument("Fehlender Wert: " + arg);
        const std::string value = argv[++i];
        if (arg == "--width") { o.width = integer(value); o.dimensionsGiven = true; }
        else if (arg == "--height") { o.height = integer(value); o.dimensionsGiven = true; }
        else if (arg == "--steps") o.steps = integer(value, true);
        else if (arg == "--clients") o.clients = integer(value);
        else if (arg == "--seed")
            o.seed = static_cast<std::uint32_t>(number(value, std::numeric_limits<std::uint32_t>::max()));
        else if (arg == "--input") o.input = value;
        else if (arg == "--output") o.output = value;
        else if (arg == "--ranks") {
            if (value.empty() || value.back() == ',')
                throw std::invalid_argument("Ungueltige Rank-Liste");
            o.ranks.clear();
            std::istringstream stream(value);
            std::string token;
            while (std::getline(stream, token, ','))
                o.ranks.push_back(integer(token, true));
        } else throw std::invalid_argument("Unbekannte Option: " + arg);
    }
    if (!o.input.empty() && o.dimensionsGiven)
        throw std::invalid_argument("--input bestimmt Breite und Hoehe; nicht mit --width/--height kombinieren");
    if (o.clients && !o.ranks.empty() &&
        static_cast<size_t>(o.clients) != o.ranks.size())
        throw std::invalid_argument("--clients passt nicht zur Laenge von --ranks");
    if (o.output.empty()) throw std::invalid_argument("--output fehlt");
    return o;
}

void printHelp(const char* executable, bool tacoMode) {
    std::cout << "Verwendung: " << executable << " [Optionen]\n"
              << "  --input DATEI        RLE-Startboard; alternativ Zufallsboard\n"
              << "  --width W --height H Board-Groesse (Standard 100x100)\n"
              << "  --seed N             Zufallsseed (Standard 42)\n"
              << "  --steps N            Generationen (Standard 10; 0 = nur Startboard)\n"
              << "  --output DATEI       Ergebnis-RLE (Standard result.rle)\n"
              << "  --verbose            Jeden abgeschlossenen Schritt ausgeben\n";
    if (tacoMode)
        std::cout << "  --clients N          Anzahl Client-Objekte (Standard: Worker-Knoten)\n"
                  << "  --ranks LISTE        z.B. 1,2,1,2; explizite Verteilung der Clients\n";
}

LocalBoard initialBoard(const Options& o) {
    if (!o.input.empty()) return loadRle(o.input);
    LocalBoard board(o.width, o.height);
    std::mt19937 generator(o.seed);
    randomize(board, generator);
    return board;
}

std::vector<int> clientRanks(const Options& o, int nodeCount, int height) {
    if (nodeCount < 1 || height < 1)
        throw std::invalid_argument("Ungueltige Knotenanzahl oder Hoehe");

    const int workers = std::max(1, nodeCount - 1);
    const int count = !o.ranks.empty() ? static_cast<int>(o.ranks.size())
                    : (o.clients ? o.clients : std::min(workers, height));

    if (count < 1 || count > height)
        throw std::invalid_argument("Mehr Clients als Board-Zeilen");
    if (!o.ranks.empty()) {
        for (int rank : o.ranks)
            if (rank < 0 || rank >= nodeCount || (rank == 0 && nodeCount > 1))
                throw std::invalid_argument("Client-Rank ungueltig: Rank 0 ist Server");
        return o.ranks;
    }

    std::vector<int> ranks;
    for (int i = 0; i < count; ++i)
        ranks.push_back(nodeCount == 1 ? 0 : 1 + i % workers);
    return ranks;
}
