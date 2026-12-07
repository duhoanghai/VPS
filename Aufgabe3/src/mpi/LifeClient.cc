#include "mpi/LifeClient.h"
#include "mpi/Message.h"
#include <stdexcept>

namespace golmpi {

LifeClient::LifeClient(const Options& options)
    : options_(options),
      buffer_(capacity(options.packed)),
      datatype_(options.packed ? MPI_PACKED : MPI_BYTE) {
}

void LifeClient::run() {
    MPI_Barrier(MPI_COMM_WORLD);
    receiveAssignment();

    for (step_ = 0; step_ < options_.steps; ++step_) {
        makeStep();
        waitForNextStep();
    }

    MPI_Barrier(MPI_COMM_WORLD);
}

void LifeClient::receiveAssignment() {
    // Der Server sendet die exklusiven Spaltengrenzen und die Feldgroesse.
    MPI_Status status;
    MPI_Recv(buffer_.data(), static_cast<int>(buffer_.size()), datatype_,
             0, ASSIGN, MPI_COMM_WORLD, &status);

    int length = 0;
    MPI_Get_count(&status, datatype_, &length);
    region_ = decode(buffer_, length, options_.packed).assignedRegion();

    if (!region_.valid()) {
        throw std::runtime_error("Ungueltige Feldzuweisung");
    }
}

void LifeClient::makeStep() {
    // Wie in Aufgabe 2: jede Zelle einzeln berechnen und schreiben.
    for (int y = 0; y < region_.height; ++y) {
        for (int x = region_.beginX; x < region_.endX; ++x) {
            const int neighbors = countNeighbors(x, y);
            const bool currentState = readCell(x, y);

            // Conway B3/S23: Geburt bei 3, Ueberleben bei 2 oder 3 Nachbarn.
            const bool nextState = neighbors == 3 ||
                                   (neighbors == 2 && currentState);
            writeCell(x, y, nextState);
        }
    }
}

int LifeClient::countNeighbors(int x, int y) {
    int neighbors = 0;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) {
                continue; // Die Zelle selbst ist kein Nachbar.
            }
            neighbors += readCell(x + dx, y + dy);
        }
    }
    return neighbors;
}

void LifeClient::waitForNextStep() {
    const Message request = Message::barrier(step_);
    const int length = encode(request, buffer_, options_.packed);

    // Blockierende Kommunikation: erst die Freigabe des Servers abwarten.
    MPI_Send(buffer_.data(), length, datatype_, 0, STEP_BARRIER,
             MPI_COMM_WORLD);

    MPI_Status status;
    MPI_Recv(buffer_.data(), static_cast<int>(buffer_.size()), datatype_,
             0, STEP_BARRIER, MPI_COMM_WORLD, &status);

    int replyLength = 0;
    MPI_Get_count(&status, datatype_, &replyLength);
    const Message reply = decode(buffer_, replyLength, options_.packed);
    const bool lastStep = (step_ + 1 == options_.steps);

    if (reply.fields[BARRIER_STEP] != step_ + 1 ||
        reply.value != static_cast<unsigned char>(lastStep)) {
        throw std::runtime_error("Ungueltige Barrierenantwort");
    }
}

} // namespace golmpi
