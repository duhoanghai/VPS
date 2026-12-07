#include "mpi/BoardServer.h"
#include "io/Rle.h"
#include "simulation/Life.h"
#include <climits>
#include <iostream>
#include <random>
#include <stdexcept>

namespace golmpi {
namespace {

// Nur der Server erzeugt oder laedt die Startbelegung.
LocalBoard createBoard(const Options& options) {
    if (!options.input.empty()) {
        return loadRle(options.input);
    }

    LocalBoard board(options.width, options.height);
    std::mt19937 generator(options.seed);
    randomize(board, generator);
    return board;
}

int checkedDimension(size_t dimension) {
    if (dimension > INT_MAX) {
        throw std::runtime_error("Board zu gross");
    }
    return static_cast<int>(dimension);
}

} // namespace

BoardServer::BoardServer(const Options& options, int clientCount)
    : options_(options),
      clientCount_(clientCount),
      boardA_(createBoard(options)),
      boardB_(boardA_.getWidth(), boardA_.getHeight()),
      current_(&boardA_),
      next_(&boardB_),
      width_(checkedDimension(boardA_.getWidth())),
      height_(checkedDimension(boardA_.getHeight())),
      arrived_(clientCount + 1, false),
      buffer_(capacity(options.packed)),
      datatype_(options.packed ? MPI_PACKED : MPI_BYTE) {
}

void BoardServer::run() {
    // Gemeinsamer Startpunkt fuer die Zeitmessung.
    MPI_Barrier(MPI_COMM_WORLD);
    const double startTime = MPI_Wtime();

    sendAssignments();
    processRequests();

    MPI_Barrier(MPI_COMM_WORLD);
    const double elapsed = MPI_Wtime() - startTime;

    // Die Dateiausgabe gehoert nicht zur gemessenen Simulationszeit.
    saveRle(*current_, options_.output);
    std::cout << "MPI " << (options_.packed ? "packed" : "byte")
              << ": " << step_ << " Schritte, " << elapsed
              << " Sekunden, Ergebnis: " << options_.output << '\n';
}

FieldRegion BoardServer::regionFor(int rank) const {
    FieldRegion region;
    region.beginX = columnBoundary(rank - 1, width_, clientCount_);
    region.endX = columnBoundary(rank, width_, clientCount_);
    region.width = width_;
    region.height = height_;
    return region;
}

void BoardServer::sendAssignments() {
    // MPI-Ranks ersetzen Logon und IP-Adressen aus Aufgabe 2.
    for (int rank = 1; rank <= clientCount_; ++rank) {
        const Message assignment = Message::assignment(regionFor(rank));
        const int length = encode(assignment, buffer_, options_.packed);

        MPI_Send(buffer_.data(), length, datatype_, rank, ASSIGN,
                 MPI_COMM_WORLD);
    }
}

void BoardServer::processRequests() {
    while (step_ < options_.steps) {
        MPI_Status status;

        // Wildcards: Anfragen aller Clients und Nachrichtentypen empfangen.
        MPI_Recv(buffer_.data(), static_cast<int>(buffer_.size()),
                 datatype_, MPI_ANY_SOURCE, MPI_ANY_TAG,
                 MPI_COMM_WORLD, &status);

        int length = 0;
        MPI_Get_count(&status, datatype_, &length);
        const Message request = decode(buffer_, length, options_.packed);
        const int rank = status.MPI_SOURCE;
        const int tag = status.MPI_TAG;
        checkClient(rank);

        // Die Barrierenantwort wird erst nach Ankunft aller Clients gesendet.
        if (tag == STEP_BARRIER) {
            handleBarrier(request, rank);
            continue;
        }

        Message reply;
        switch (tag) {
            case READ:
                reply = handleRead(request);
                break;
            case WRITE:
                reply = handleWrite(request, rank);
                break;
            default:
                throw std::runtime_error("Unbekannter MPI-Tag");
        }

        // READ und WRITE werden sofort beantwortet.
        const int replyLength = encode(reply, buffer_, options_.packed);
        MPI_Send(buffer_.data(), replyLength, datatype_, rank, tag,
                 MPI_COMM_WORLD);
    }
}

} // namespace golmpi
