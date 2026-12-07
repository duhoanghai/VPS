#include "mpi/BoardServer.h"
#include "mpi/LifeClient.h"
#include "mpi/Options.h"
#include <mpi.h>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank = 0;
    int processCount = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processCount);

    try {
        const Options options = parse(argc, argv);
        if (options.help) {
            if (rank == 0) {
                std::cout << "mpirun -np N ./bin/gol_mpi "
                          << "[--mode byte|packed] [--steps N] "
                          << "[--width W] [--height H] [--seed N] "
                          << "[--input PATH] [--output PATH]\n";
            }
        } else {
            if (processCount < 2) {
                throw std::runtime_error("Mindestens 2 Prozesse erforderlich");
            }

            // SPMD: alle Prozesse starten dasselbe Programm.
            // Rank 0 ist Server, alle weiteren Ranks sind Clients.
            if (rank == 0) {
                golmpi::BoardServer server(options, processCount - 1);
                server.run();
            } else {
                golmpi::LifeClient client(options);
                client.run();
            }
        }

        MPI_Finalize();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Rank " << rank << ": " << error.what() << '\n';
        // Andere Prozesse duerfen bei einem Fehler nicht in MPI_Recv haengen.
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }
}
