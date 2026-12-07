#include <mpi.h>
#include "mpi/Options.h"
#include "mpi/BoardServer.h"
#include "mpi/LifeClient.h"
#include <iostream>
#include <stdexcept>

// SPMD: dieselbe Binary fuer alle Prozesse. Die Rolle ergibt sich aus dem Rank.
int main(int argc,char** argv) {
    MPI_Init(&argc,&argv);
    int rank=0,size=0;
    MPI_Comm_rank(MPI_COMM_WORLD,&rank);
    MPI_Comm_size(MPI_COMM_WORLD,&size);
    try {
        const Options o=parse(argc,argv);
        if (o.help) {
            if (rank==0) std::cout<<"mpirun -np N ./bin/gol_mpi [--mode byte|packed] [--steps N] [--width W] [--height H] [--seed N] [--input PATH] [--output PATH]\n";
        } else {
            if (size<2) throw std::runtime_error("Mindestens 2 Prozesse: ein Server und ein Client");
            if (rank==0) golmpi::runServer(o,size-1);
            else golmpi::runClient(o);
        }
        MPI_Finalize();
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"Rank "<<rank<<": "<<e.what()<<'\n';
        // Ein Fehler darf die anderen Prozesse nicht in MPI_Recv blockieren.
        MPI_Abort(MPI_COMM_WORLD,1);
        return 1;
    }
}
