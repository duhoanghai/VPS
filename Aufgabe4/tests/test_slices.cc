#include "simulation/Slice.h"
#include "simulation/Life.h"
#include "simulation/Options.h"
#include <iostream>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void compare(int width, int height, int clients, int steps) {
    std::mt19937 rng(42);
    LocalBoard reference(width, height), next(width, height);
    randomize(reference, rng);
    SharedBoard shared(width, height);

    for (int y = 0; y < height; ++y)
        for (int w = 0; w < wordCount(width); ++w)
            shared.initializeWord(y, w, packWord(reference, y, w));

    std::vector<SliceWorker> workers;
    for (const auto& slice : splitRows(height, clients))
        workers.emplace_back(width, height, slice);

    for (int generation = 0; generation <= steps; ++generation) {
        // Jede Zelle mit der unabhängigen lokalen Referenz vergleichen.
        for (int y = 0; y < height; ++y)
            for (int w = 0; w < wordCount(width); ++w)
                check(shared.readWord(y, w) == packWord(reference, y, w),
                      "SharedBoard und Referenz verschieden");

        if (generation == steps) break;

        // Umgekehrte Reihenfolge prüft, dass alle Clients NUR die alte
        // Generation lesen - unabhängig von der Ausführungsreihenfolge.
        int rows = 0;
        for (auto it = workers.rbegin(); it != workers.rend(); ++it) {
            rows += it->step([&](int y, int w) { return shared.readWord(y, w); },
                             [&](int y, int w, CellWord word) {
                                 shared.writeNextWord(y, w, word);
                             });
        }
        check(rows == height, "fehlende Zeilen");
        shared.commitGeneration();
        simulateStep(reference, next);
        std::swap(reference, next);
    }
}

int main() {
    try {
        int cases = 0;
        // Kleine Torus-Boards, ungleiche Zeilenverteilung und Wortgrenzen.
        for (int w : {1, 2, 4, 17, 63, 64, 65, 130})
            for (int h : {1, 2, 3, 5, 9})
                for (int clients = 1; clients <= h; ++clients) {
                    compare(w, h, clients, 8);
                    ++cases;
                }
        Options o;
        o.clients = 5;
        check(clientRanks(o, 3, 10) == std::vector<int>({1, 2, 1, 2, 1}),
              "Round-robin-Verteilung");
        o.ranks = {2, 2, 1, 1, 1};
        check(clientRanks(o, 3, 10) == o.ranks, "Explizite Verteilung");
        bool rejected = false;
        o.ranks = {0, 1, 2, 1, 2};
        try { clientRanks(o, 3, 10); }
        catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "Server-Rank als Client akzeptiert");
        std::cout << "PASS: " << cases << " Ausschnitt-Tests und Client-Verteilung\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
