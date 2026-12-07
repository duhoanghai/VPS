#ifndef VPS_MPI_BOARD_SERVER_H
#define VPS_MPI_BOARD_SERVER_H

#include "board/LocalBoard.h"
#include "mpi/FieldRegion.h"
#include "mpi/Message.h"
#include "mpi/Options.h"
#include <mpi.h>
#include <vector>

namespace golmpi {

// Rank 0: verwaltet das Spielfeld und synchronisiert die Clients.
class BoardServer {
public:
    BoardServer(const Options& options, int clientCount);
    void run();

private:
    Options options_;
    int clientCount_;
    LocalBoard boardA_;
    LocalBoard boardB_;
    LocalBoard* current_;
    LocalBoard* next_;
    int width_;
    int height_;
    int step_ = 0;
    int arrivedCount_ = 0;
    std::vector<bool> arrived_;
    std::vector<char> buffer_;
    MPI_Datatype datatype_;

    FieldRegion regionFor(int rank) const;
    void sendAssignments();
    void processRequests();
    void checkClient(int rank) const;
    void checkCell(const Message& request) const;

    // Einzelne Nachrichtentypen: Lesen, Schreiben, Barriere.
    Message handleRead(const Message& request) const;
    Message handleWrite(const Message& request, int rank);
    void handleBarrier(const Message& request, int rank);
    void completeStep();
};

} // namespace golmpi
#endif
