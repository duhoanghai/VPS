#include "taco_life/TacoClient.h"

TacoClient::TacoClient(taco::ObjectPtr<SharedBoard> board, int width, int height,
                       int firstRow, int rows)
    : board_(board), worker_(width, height, Slice{firstRow, rows}) {}

int TacoClient::step() {
    // invoke: synchroner entfernter Methodenaufruf MIT Rückgabewert.
    // Es wird nur die unveränderliche alte Generation gelesen.
    const auto read = [this](int row, int word) -> CellWord {
        return board_->invoke(taco::m2f(&SharedBoard::readWord, row, word));
    };

    // call: synchroner entfernter Methodenaufruf OHNE Rückgabewert.
    // Die Funktion kehrt erst zurück, wenn das Wort geschrieben wurde.
    const auto write = [this](int row, int word, CellWord value) {
        board_->call(taco::m2f(&SharedBoard::writeNextWord, row, word, value));
    };

    return worker_.step(read, write);
}
