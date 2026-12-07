#include "mpi/LifeClient.h"
#include "mpi/Message.h"
#include <stdexcept>

namespace golmpi {
namespace {

// Toroidales Spielfeld: gegenueberliegende Raender sind verbunden.
// Fuer Nachbarzellen reicht die Korrektur um genau eine Position.
int wrap(int coordinate, int size) {
    if (coordinate < 0) {
        return size - 1;
    }
    if (coordinate == size) {
        return 0;
    }
    return coordinate;
}

} // namespace

bool LifeClient::readCell(int x, int y) {
    const Message request = Message::cell(wrap(x, region_.width),
                                          wrap(y, region_.height), step_);
    const int length = encode(request, buffer_, options_.packed);

    // READ-Anfrage senden und auf den aktuellen Zellzustand warten.
    MPI_Send(buffer_.data(), length, datatype_, 0, READ, MPI_COMM_WORLD);

    MPI_Status status;
    MPI_Recv(buffer_.data(), static_cast<int>(buffer_.size()), datatype_,
             0, READ, MPI_COMM_WORLD, &status);

    int replyLength = 0;
    MPI_Get_count(&status, datatype_, &replyLength);
    const Message reply = decode(buffer_, replyLength, options_.packed);
    if (reply.value > 1) {
        throw std::runtime_error("Ungueltiger Zellzustand");
    }
    return reply.value == 1;
}

void LifeClient::writeCell(int x, int y, bool nextState) {
    const Message request = Message::cell(x, y, step_, nextState);
    const int length = encode(request, buffer_, options_.packed);

    // WRITE-Anfrage fuer die neue Generation senden.
    MPI_Send(buffer_.data(), length, datatype_, 0, WRITE, MPI_COMM_WORLD);

    // Erst nach Bestaetigung des Servers darf der Client weiterarbeiten.
    MPI_Status status;
    MPI_Recv(buffer_.data(), static_cast<int>(buffer_.size()), datatype_,
             0, WRITE, MPI_COMM_WORLD, &status);

    int replyLength = 0;
    MPI_Get_count(&status, datatype_, &replyLength);
    decode(buffer_, replyLength, options_.packed);
}

} // namespace golmpi
