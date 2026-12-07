#ifndef VPS_MPI_BOARD_SERVER_H
#define VPS_MPI_BOARD_SERVER_H
#include "mpi/Options.h"
namespace golmpi {
// Rank 0: Spielfeld verwalten, Anfragen bearbeiten, Generationen wechseln.
void runServer(const Options& o, int clients);
}
#endif
