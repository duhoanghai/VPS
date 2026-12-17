#include "taco_life/Coordinator.h"
#include "taco_life/TacoClient.h"
#include "io/Rle.h"
#include <chrono>
#include <climits>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
using BoardPtr = taco::ObjectPtr<SharedBoard>;
using ClientPtr = taco::ObjectPtr<TacoClient>;

// Das Startboard wird genau einmal auf den Server übertragen.
BoardPtr createBoard(const LocalBoard& initial, int width, int height) {
    BoardPtr board = taco::allocate<SharedBoard>(0)(width, height);
    for (int y = 0; y < height; ++y)
        for (int word = 0; word < wordCount(width); ++word)
            board->call(taco::m2f(&SharedBoard::initializeWord, y, word,
                                  packWord(initial, y, word)));
    return board;
}

std::vector<ClientPtr> createClients(BoardPtr board, int width, int height,
                                      const std::vector<int>& ranks) {
    const auto slices = splitRows(height, static_cast<int>(ranks.size()));
    std::vector<ClientPtr> clients;
    clients.reserve(ranks.size());

    for (size_t i = 0; i < ranks.size(); ++i) {
        // allocate erzeugt das Objekt im Adressraum des angegebenen Knotens.
        clients.push_back(taco::allocate<TacoClient>(ranks[i])(
            board, width, height, slices[i].first, slices[i].rows));
        std::cout << "Client " << i << ": Knoten " << ranks[i]
                  << ", Zeilen " << slices[i].first << " bis "
                  << slices[i].first + slices[i].rows - 1 << '\n';
    }
    return clients;
}

void oneGeneration(BoardPtr board, std::vector<ClientPtr>& clients, int height) {
    // Future-Objekte müssen bis zum Eintreffen ALLER Ergebnisse gültig bleiben.
    std::unique_ptr<taco::Future<int>[]> done(new taco::Future<int>[clients.size()]);

    // Zuerst alle RMI-Aufrufe abschicken. Dadurch können verschiedene Knoten
    // zeitgleich rechnen, statt die Clients nacheinander zu blockieren.
    for (size_t i = 0; i < clients.size(); ++i)
        clients[i]->apply(taco::m2f(&TacoClient::step), done[i]);

    // Erst jetzt auf alle Ergebnisse warten. Das ist unsere Zeitschritt-Barriere.
    long long rowsWritten = 0;
    for (size_t i = 0; i < clients.size(); ++i) {
        const int rows = done[i];  // blockiert, falls das Ergebnis noch nicht da ist
        rowsWritten += rows;
    }
    if (rowsWritten != height)
        throw std::runtime_error("Nicht alle Board-Zeilen bearbeitet");

    // Niemand liest jetzt mehr die alte Generation. Puffer sicher tauschen.
    board->call(taco::m2f(&SharedBoard::commitGeneration));
}

LocalBoard collectResult(BoardPtr board, int width, int height) {
    LocalBoard result(width, height);
    for (int y = 0; y < height; ++y)
        for (int word = 0; word < wordCount(width); ++word)
            unpackWord(result, y, word,
                       board->invoke(taco::m2f(&SharedBoard::readWord, y, word)));
    return result;
}
}

int runTaco(const Options& options) {
    LocalBoard initial = initialBoard(options);
    if (initial.getWidth() > INT_MAX || initial.getHeight() > INT_MAX - 2)
        throw std::invalid_argument("Board ist zu gross");
    const int width = static_cast<int>(initial.getWidth());
    const int height = static_cast<int>(initial.getHeight());
    const int nodes = static_cast<int>(taco::nodes());
    const auto ranks = clientRanks(options, nodes, height);

    std::cout << "TACO: " << nodes << " Knoten, " << ranks.size()
              << " Clients, " << width << "x" << height
              << ", " << options.steps << " Schritte\n";

    BoardPtr board = createBoard(initial, width, height);
    auto clients = createClients(board, width, height, ranks);

    // Nur eigentliche Simulation messen: keine Initialisierung,
    // RLE-Ein-/Ausgabe oder Objekterzeugung. RMI und Futures sind enthalten.
    const auto begin = std::chrono::steady_clock::now();
    for (int step = 0; step < options.steps; ++step) {
        oneGeneration(board, clients, height);
        if (options.verbose)
            std::cout << "Zeitschritt " << step + 1 << " abgeschlossen\n";
    }
    const auto end = std::chrono::steady_clock::now();

    saveRle(collectResult(board, width, height), options.output);
    const double seconds = std::chrono::duration<double>(end - begin).count();
    std::cout << std::fixed << std::setprecision(9)
              << "TACO: " << options.steps << " Schritte, " << seconds
              << " Sekunden, Ergebnis: " << options.output << '\n'
              << "TIME_SECONDS=" << seconds << '\n';
    // Alle RMI-Aufrufe sind abgeschlossen. Das Prozessende gibt den Speicher
    // der verteilten Objekte frei (die Objekte leben bis zum Programmende).
    return 0;
}
