#include "mpi/LifeClient.h"
#include "mpi/Message.h"
#include <mpi.h>
#include <stdexcept>
#include <vector>

namespace golmpi {
namespace {
// Toroidales Spielfeld: linke/rechte sowie obere/untere Raender verbinden.
int wrap(int x,int n) { return x<0?n-1:(x==n?0:x); }
}

void runClient(const Options& o) {
    std::vector<char> buf(capacity(o.packed));
    const MPI_Datatype datatype=o.packed?MPI_PACKED:MPI_BYTE;
    MPI_Status status;
    int n=0;
    MPI_Barrier(MPI_COMM_WORLD);
    // Auf die Feldzuweisung des Servers warten.
    MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,0,ASSIGN,MPI_COMM_WORLD,&status);
    MPI_Get_count(&status,datatype,&n);
    const Message assignment=decode(buf,n,o.packed);
    const int x1=assignment.fields[X_BEGIN],x2=assignment.fields[X_END],w=assignment.fields[BOARD_WIDTH],h=assignment.fields[BOARD_HEIGHT];
    if (w<1 || h<1 || x1<0 || x1>x2 || x2>w) throw std::runtime_error("Ungueltige Feldzuweisung");
    for (int step=0;step<o.steps;++step) {
        // Wie in LifeClient aus Aufgabe 2: jede Zelle einzeln erfragen.
        const auto aliveAt=[&](int x,int y) {
            Message req;
            req.fields[CELL_X]=wrap(x,w);
            req.fields[CELL_Y]=wrap(y,h);
            req.fields[CELL_STEP]=step;
            const int len=encode(req,buf,o.packed);
            MPI_Send(buf.data(),len,datatype,0,READ,MPI_COMM_WORLD);
            MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,0,READ,MPI_COMM_WORLD,&status);
            MPI_Get_count(&status,datatype,&n);
            return decode(buf,n,o.packed).value==1;
        };
        // B3/S23: Geburt bei 3 Nachbarn, Ueberleben bei 2 oder 3.
        for (int y=0;y<h;++y) for (int x=x1;x<x2;++x) {
            int neighbors=0;
            for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx)
                if (dx || dy) neighbors+=aliveAt(x+dx,y+dy);
            const bool current=aliveAt(x,y);
            Message req;
            req.fields[CELL_X]=x;
            req.fields[CELL_Y]=y;
            req.fields[CELL_STEP]=step;
            req.value=(neighbors==3 || (neighbors==2 && current));
            const int len=encode(req,buf,o.packed);
            MPI_Send(buf.data(),len,datatype,0,WRITE,MPI_COMM_WORLD);
            MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,0,WRITE,MPI_COMM_WORLD,&status);
            MPI_Get_count(&status,datatype,&n);
            decode(buf,n,o.packed);
        }
        // Barriere: keine neue Generation vor der Freigabe von Rank 0.
        Message barrier;
        barrier.fields[BARRIER_STEP]=step;
        const int len=encode(barrier,buf,o.packed);
        MPI_Send(buf.data(),len,datatype,0,STEP_BARRIER,MPI_COMM_WORLD);
        MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,0,STEP_BARRIER,MPI_COMM_WORLD,&status);
        MPI_Get_count(&status,datatype,&n);
        const Message reply=decode(buf,n,o.packed);
        if (reply.fields[BARRIER_STEP]!=step+1 || bool(reply.value)!=(step+1==o.steps))
            throw std::runtime_error("Ungueltige Barrierenantwort");
    }
    MPI_Barrier(MPI_COMM_WORLD);
}
}
