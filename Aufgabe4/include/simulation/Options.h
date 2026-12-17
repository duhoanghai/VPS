#ifndef OPTIONS_H
#define OPTIONS_H

#include "board/LocalBoard.h"
#include <cstdint>
#include <string>
#include <vector>

struct Options {
    int width = 100;
    int height = 100;
    int steps = 10;
    int clients = 0;  // 0 intern: automatische Client-Anzahl
    std::uint32_t seed = 42;
    std::string input;
    std::string output = "result.rle";
    std::vector<int> ranks;
    bool verbose = false;
    bool help = false;
    bool dimensionsGiven = false;
};

Options parseOptions(int argc, char** argv);
void printHelp(const char* executable, bool tacoMode);
LocalBoard initialBoard(const Options& options);
std::vector<int> clientRanks(const Options& options, int nodeCount, int height);

#endif
