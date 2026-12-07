#include "mpi/BoardServer.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace golmpi {

void BoardServer::checkClient(int rank) const {
    if (rank < 1 || rank > clientCount_ || arrived_[rank]) {
        throw std::runtime_error("Unerwarteter Client");
    }
}

void BoardServer::checkCell(const Message& request) const {
    const int x = request.fields[CELL_X];
    const int y = request.fields[CELL_Y];
    const int requestedStep = request.fields[CELL_STEP];

    if (x < 0 || x >= width_ || y < 0 || y >= height_ ||
        requestedStep != step_) {
        throw std::runtime_error("Ungueltige Koordinaten oder Zeitschritt");
    }
}

Message BoardServer::handleRead(const Message& request) const {
    checkCell(request);
    const int x = request.fields[CELL_X];
    const int y = request.fields[CELL_Y];

    // Alle Clients lesen nur aus der alten Generation.
    Message reply;
    reply.value = (current_->readPos(x, y) == alive);
    return reply;
}

Message BoardServer::handleWrite(const Message& request, int rank) {
    checkCell(request);
    const int x = request.fields[CELL_X];
    const int y = request.fields[CELL_Y];

    // Ein Client darf ausschliesslich in seinen eigenen Bereich schreiben.
    if (!regionFor(rank).contains(x, y) || request.value > 1) {
        throw std::runtime_error("Ungueltiger Schreibzugriff");
    }

    // Double Buffering: die neue Generation entsteht im zweiten Board.
    next_->setPos(x, y, request.value == 1 ? alive : dead);
    return Message{}; // Bestaetigung der Anfrage.
}

void BoardServer::handleBarrier(const Message& request, int rank) {
    if (request.fields[BARRIER_STEP] != step_) {
        throw std::runtime_error("Falscher Zeitschritt an der Barriere");
    }

    arrived_[rank] = true;
    ++arrivedCount_;

    // Solange ein Client noch rechnet, bleibt die alte Generation aktiv.
    if (arrivedCount_ == clientCount_) {
        completeStep();
    }
}

void BoardServer::completeStep() {
    std::swap(current_, next_);
    ++step_;
    std::cerr << "Zeitschritt " << step_ << " abgeschlossen\n";

    // Die letzte Antwort signalisiert gleichzeitig das Simulationsende.
    const bool finished = (step_ == options_.steps);
    const Message reply = Message::barrier(step_, finished);
    const int length = encode(reply, buffer_, options_.packed);

    for (int rank = 1; rank <= clientCount_; ++rank) {
        MPI_Send(buffer_.data(), length, datatype_, rank, STEP_BARRIER,
                 MPI_COMM_WORLD);
    }

    std::fill(arrived_.begin(), arrived_.end(), false);
    arrivedCount_ = 0;
}

} // namespace golmpi
