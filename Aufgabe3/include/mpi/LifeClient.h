#ifndef VPS_MPI_LIFE_CLIENT_H
#define VPS_MPI_LIFE_CLIENT_H

#include "mpi/FieldRegion.h"
#include "mpi/Options.h"
#include <mpi.h>
#include <vector>

namespace golmpi {

// Rank > 0: berechnet ausschliesslich den eigenen Spielfeldausschnitt.
class LifeClient {
public:
    explicit LifeClient(const Options& options);
    void run();

private:
    Options options_;
    FieldRegion region_;
    int step_ = 0;
    std::vector<char> buffer_;
    MPI_Datatype datatype_;

    void receiveAssignment();
    void makeStep();
    int countNeighbors(int x, int y);
    bool readCell(int x, int y);
    void writeCell(int x, int y, bool nextState);
    void waitForNextStep();
};

} // namespace golmpi
#endif
