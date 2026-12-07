#include "mpi/BoardServer.h"
#include "mpi/Message.h"
#include "board/LocalBoard.h"
#include "io/Rle.h"
#include "simulation/Life.h"
#include <mpi.h>
#include <algorithm>
#include <climits>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

namespace golmpi {
namespace {
// Exklusive Spaltengrenzen wie in Aufgabe 2; auch leere Bereiche sind erlaubt.
int boundary(int index,int width,int clients) {
    return static_cast<int>(static_cast<long long>(index)*width/clients);
}
}

void runServer(const Options& o,int clients) {
    LocalBoard board=o.input.empty()?LocalBoard(o.width,o.height):loadRle(o.input);
    if (o.input.empty()) {
        std::mt19937 gen(o.seed);
        randomize(board,gen);
    }
    if (board.getWidth()>INT_MAX || board.getHeight()>INT_MAX) throw std::runtime_error("Board zu gross");
    const int w=static_cast<int>(board.getWidth()), h=static_cast<int>(board.getHeight());
    // Double Buffering: nur aus current lesen und nach future schreiben.
    LocalBoard next(w,h);
    LocalBoard *current=&board,*future=&next;
    std::vector<char> buf(capacity(o.packed));
    const MPI_Datatype datatype=o.packed?MPI_PACKED:MPI_BYTE;
    std::vector<bool> arrived(clients+1,false);
    int count=0, step=0;
    MPI_Barrier(MPI_COMM_WORLD);
    const double t0=MPI_Wtime();
    // MPI-Ranks ersetzen Logon und IP-Adressen. Jeder Client bekommt seinen Bereich.
    for (int rank=1;rank<=clients;++rank) {
        Message assignment;
        assignment.fields[X_BEGIN]=boundary(rank-1,w,clients);
        assignment.fields[X_END]=boundary(rank,w,clients);
        assignment.fields[BOARD_WIDTH]=w;
        assignment.fields[BOARD_HEIGHT]=h;
        const int n=encode(assignment,buf,o.packed);
        MPI_Send(buf.data(),n,datatype,rank,ASSIGN,MPI_COMM_WORLD);
    }
    // Anfragen aller Clients in beliebiger Reihenfolge empfangen.
    while (step<o.steps) {
        MPI_Status status;
        MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,MPI_ANY_SOURCE,MPI_ANY_TAG,MPI_COMM_WORLD,&status);
        int n=0;
        MPI_Get_count(&status,datatype,&n);
        const Message req=decode(buf,n,o.packed);
        const int rank=status.MPI_SOURCE, tag=status.MPI_TAG;
        if (rank<1 || rank>clients || arrived[rank]) throw std::runtime_error("Unerwarteter Client");
        if (tag==STEP_BARRIER) {
            if (req.fields[BARRIER_STEP]!=step) throw std::runtime_error("Falscher Zeitschritt");
            arrived[rank]=true;
            ++count;
            // Erst wenn alle Clients fertig sind, wird die Generation gewechselt.
            if (count==clients) {
                std::swap(current,future);
                ++step;
                std::cerr<<"Zeitschritt "<<step<<" abgeschlossen\n";
                Message reply;
                reply.fields[BARRIER_STEP]=step;
                reply.value=(step==o.steps);
                const int len=encode(reply,buf,o.packed);
                for (int peer=1;peer<=clients;++peer)
                    MPI_Send(buf.data(),len,datatype,peer,STEP_BARRIER,MPI_COMM_WORLD);
                std::fill(arrived.begin(),arrived.end(),false);
                count=0;
            }
            continue;
        }
        const int x=req.fields[CELL_X], y=req.fields[CELL_Y];
        if (x<0 || x>=w || y<0 || y>=h || req.fields[CELL_STEP]!=step)
            throw std::runtime_error("Ungueltige Koordinaten oder Zeitschritt");
        // READ verwendet immer die alte Generation; WRITE nur die neue.
        Message reply;
        if (tag==READ) reply.value=(current->readPos(x,y)==alive);
        else if (tag==WRITE) {
            if (x<boundary(rank-1,w,clients) || x>=boundary(rank,w,clients) || req.value>1)
                throw std::runtime_error("Schreibzugriff ausserhalb des Client-Bereichs");
            future->setPos(x,y,req.value?alive:dead);
        } else throw std::runtime_error("Unbekannter Tag");
        const int len=encode(reply,buf,o.packed);
        MPI_Send(buf.data(),len,datatype,rank,tag,MPI_COMM_WORLD);
    }
    MPI_Barrier(MPI_COMM_WORLD);
    // Zeitmessung ohne RLE-Dateiausgabe.
    const double elapsed=MPI_Wtime()-t0;
    saveRle(*current,o.output);
    std::cout<<"MPI "<<(o.packed?"packed":"byte")<<": "<<step<<" Schritte, "<<elapsed<<" Sekunden, Ergebnis: "<<o.output<<'\n';
}
}
