#ifndef VPS_MPI_LIFE_CLIENT_H
#define VPS_MPI_LIFE_CLIENT_H
#include "mpi/Options.h"
namespace golmpi {
// Rank > 0: zugewiesene Spalten nach den Life-Regeln berechnen.
void runClient(const Options& o);
}
#endif
