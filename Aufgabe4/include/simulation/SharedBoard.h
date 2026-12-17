#ifndef SHARED_BOARD_H
#define SHARED_BOARD_H

#include "board/LocalBoard.h"
#include <cstdint>

// 64 benachbarte Zellen als EIN skalarer RMI-Parameter.
// TACO kann laut Tutorial keine STL-Vektoren per RMI übertragen.
using CellWord = std::uint64_t;
constexpr int CELLS_PER_WORD = 64;
int wordCount(int width);

CellWord packWord(const LocalBoard& board, int row, int word);
void unpackWord(LocalBoard& board, int row, int word, CellWord value);

// Zentrales Board auf TACO-Knoten 0. Clients lesen nur die alte Generation
// und schreiben disjunkte Zeilen in die neue Generation.
class SharedBoard {
public:
    SharedBoard(int width, int height);

    void initializeWord(int row, int word, CellWord value);
    CellWord readWord(int row, int word);
    void writeNextWord(int row, int word, CellWord value);
    void commitGeneration();

private:
    LocalBoard current_;
    LocalBoard next_;
};

#endif
