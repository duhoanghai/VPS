#include "simulation/SharedBoard.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

int wordCount(int width) {
    return width / CELLS_PER_WORD + (width % CELLS_PER_WORD != 0);
}

CellWord packWord(const LocalBoard& board, int row, int word) {
    if (row < 0 || static_cast<size_t>(row) >= board.getHeight() ||
        word < 0 || word >= wordCount(static_cast<int>(board.getWidth())))
        throw std::out_of_range("packWord: ungueltiger Index");

    const size_t start = static_cast<size_t>(word) * CELLS_PER_WORD;
    const size_t count = std::min<size_t>(CELLS_PER_WORD, board.getWidth() - start);
    CellWord result = 0;
    for (size_t bit = 0; bit < count; ++bit) {
        if (board.readPos(start + bit, row) == alive)
            result |= CellWord(1) << bit;
    }
    return result;
}

void unpackWord(LocalBoard& board, int row, int word, CellWord value) {
    if (row < 0 || static_cast<size_t>(row) >= board.getHeight() ||
        word < 0 || word >= wordCount(static_cast<int>(board.getWidth())))
        throw std::out_of_range("unpackWord: ungueltiger Index");

    const size_t start = static_cast<size_t>(word) * CELLS_PER_WORD;
    const size_t count = std::min<size_t>(CELLS_PER_WORD, board.getWidth() - start);
    // Bei einer Breite, die nicht durch 64 teilbar ist, Padding ignorieren.
    for (size_t bit = 0; bit < count; ++bit)
        board.setPos(start + bit, row, (value & (CellWord(1) << bit)) ? alive : dead);
}

SharedBoard::SharedBoard(int width, int height)
    : current_(width, height), next_(width, height) {}

void SharedBoard::initializeWord(int row, int word, CellWord value) {
    unpackWord(current_, row, word, value);
}

CellWord SharedBoard::readWord(int row, int word) {
    return packWord(current_, row, word);
}

void SharedBoard::writeNextWord(int row, int word, CellWord value) {
    unpackWord(next_, row, word, value);
}

void SharedBoard::commitGeneration() {
    // Ausschließlich der Server ruft diese Methode auf, nachdem ALLE
    // Clients ihre neue Generation vollständig geschrieben haben.
    std::swap(current_, next_);
}
