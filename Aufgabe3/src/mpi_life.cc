#include <mpi.h>
#include "board/LocalBoard.h"
#include "io/Rle.h"
#include "simulation/Life.h"
#include <algorithm>
#include <climits>
#include <cstring>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// Die Tags ersetzen den Diskriminator der Nachrichten aus Aufgabe 2.
enum Tag { ASSIGN=1, READ=2, WRITE=3, STEP_BARRIER=4 };
struct Message { int fields[4] = {0,0,0,0}; unsigned char value = 0; };
struct Options {
    bool packed=false, help=false;
    int width=20, height=20, steps=10;
    unsigned seed=42;
    std::string input, output="mpi.rle";
};
Options parse(int argc, char** argv) {
    Options o;
    for (int i=1; i<argc; ++i) {
        std::string a=argv[i];
        if (a=="--help" || a=="-h") { o.help=true; return o; }
        if (++i==argc) throw std::invalid_argument("Wert fehlt fuer "+a);
        std::string v=argv[i];
        if (a=="--mode") {
            if (v!="byte" && v!="packed") throw std::invalid_argument("Modus: byte oder packed");
            o.packed=(v=="packed");
        } else if (a=="--width") o.width=std::stoi(v);
        else if (a=="--height") o.height=std::stoi(v);
        else if (a=="--steps") o.steps=std::stoi(v);
        else if (a=="--seed") o.seed=static_cast<unsigned>(std::stoul(v));
        else if (a=="--input") o.input=v;
        else if (a=="--output") o.output=v;
        else throw std::invalid_argument("Unbekanntes Argument: "+a);
    }
    if (o.width<1 || o.height<1 || o.steps<1) throw std::invalid_argument("Breite, Hoehe und Schritte muessen positiv sein");
    return o;
}

// Nur Serialisierung, KEINE Netzwerk-Abstraktionsschicht: MPI_Send und
// MPI_Recv stehen direkt im Server- bzw. Client-Code.
int capacity(bool packed) {
    if (!packed) return 4*sizeof(int)+1;
    int a=0,b=0;
    MPI_Pack_size(4,MPI_INT,MPI_COMM_WORLD,&a);
    MPI_Pack_size(1,MPI_UNSIGNED_CHAR,MPI_COMM_WORLD,&b);
    return a+b;
}
int encode(const Message& m, std::vector<char>& buffer, bool packed) {
    if (!packed) {
        std::memcpy(buffer.data(),m.fields,sizeof(m.fields));
        std::memcpy(buffer.data()+sizeof(m.fields),&m.value,1);
        return sizeof(m.fields)+1;
    }
    int pos=0;
    MPI_Pack(m.fields,4,MPI_INT,buffer.data(),static_cast<int>(buffer.size()),&pos,MPI_COMM_WORLD);
    MPI_Pack(&m.value,1,MPI_UNSIGNED_CHAR,buffer.data(),static_cast<int>(buffer.size()),&pos,MPI_COMM_WORLD);
    return pos;
}
Message decode(std::vector<char>& buffer, int n, bool packed) {
    Message m;
    if (n<0 || n>static_cast<int>(buffer.size())) throw std::runtime_error("Ungueltige Nachrichtengroesse");
    if (!packed) {
        if (n!=static_cast<int>(sizeof(m.fields)+1)) throw std::runtime_error("Ungueltige BYTE-Nachricht");
        std::memcpy(m.fields,buffer.data(),sizeof(m.fields));
        std::memcpy(&m.value,buffer.data()+sizeof(m.fields),1);
    } else {
        int pos=0;
        MPI_Unpack(buffer.data(),n,&pos,m.fields,4,MPI_INT,MPI_COMM_WORLD);
        MPI_Unpack(buffer.data(),n,&pos,&m.value,1,MPI_UNSIGNED_CHAR,MPI_COMM_WORLD);
        if (pos!=n) throw std::runtime_error("Ungueltige PACKED-Nachricht");
    }
    return m;
}
int boundary(int index,int width,int clients) {
    return static_cast<int>(static_cast<long long>(index)*width/clients);
}
void runServer(const Options& o,int clients) {
    LocalBoard board=o.input.empty()?LocalBoard(o.width,o.height):loadRle(o.input);
    if (o.input.empty()) { std::mt19937 gen(o.seed); randomize(board,gen); }
    if (board.getWidth()>INT_MAX || board.getHeight()>INT_MAX) throw std::runtime_error("Board zu gross");
    const int w=static_cast<int>(board.getWidth()), h=static_cast<int>(board.getHeight());
    LocalBoard next(w,h);
    LocalBoard *current=&board,*future=&next;
    std::vector<char> buf(capacity(o.packed));
    const MPI_Datatype datatype=o.packed?MPI_PACKED:MPI_BYTE;
    std::vector<bool> arrived(clients+1,false);
    int count=0, step=0;
    MPI_Barrier(MPI_COMM_WORLD);
    const double t0=MPI_Wtime();
    for (int rank=1;rank<=clients;++rank) {
        Message assignment;
        assignment.fields[0]=boundary(rank-1,w,clients);
        assignment.fields[1]=boundary(rank,w,clients);
        assignment.fields[2]=w; assignment.fields[3]=h;
        const int n=encode(assignment,buf,o.packed);
        MPI_Send(buf.data(),n,datatype,rank,ASSIGN,MPI_COMM_WORLD);
    }
    while (step<o.steps) {
        MPI_Status status;
        MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,MPI_ANY_SOURCE,MPI_ANY_TAG,MPI_COMM_WORLD,&status);
        int n=0; MPI_Get_count(&status,datatype,&n);
        const Message req=decode(buf,n,o.packed);
        const int rank=status.MPI_SOURCE, tag=status.MPI_TAG;
        if (rank<1 || rank>clients || arrived[rank]) throw std::runtime_error("Unerwarteter Client");
        if (tag==STEP_BARRIER) {
            if (req.fields[0]!=step) throw std::runtime_error("Falscher Zeitschritt");
            arrived[rank]=true; ++count;
            if (count==clients) {
                std::swap(current,future); ++step;
                std::cerr<<"Zeitschritt "<<step<<" abgeschlossen\n";
                Message reply; reply.fields[0]=step; reply.value=(step==o.steps);
                const int len=encode(reply,buf,o.packed);
                for (int peer=1;peer<=clients;++peer)
                    MPI_Send(buf.data(),len,datatype,peer,STEP_BARRIER,MPI_COMM_WORLD);
                std::fill(arrived.begin(),arrived.end(),false); count=0;
            }
            continue;
        }
        const int x=req.fields[0], y=req.fields[1];
        if (x<0 || x>=w || y<0 || y>=h || req.fields[2]!=step)
            throw std::runtime_error("Ungueltige Koordinaten oder Zeitschritt");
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
    const double elapsed=MPI_Wtime()-t0;
    saveRle(*current,o.output);
    std::cout<<"MPI "<<(o.packed?"packed":"byte")<<": "<<step<<" Schritte, "<<elapsed<<" Sekunden, Ergebnis: "<<o.output<<'\n';
}
int wrap(int x,int n) { return x<0?n-1:(x==n?0:x); }
void runClient(const Options& o) {
    std::vector<char> buf(capacity(o.packed));
    const MPI_Datatype datatype=o.packed?MPI_PACKED:MPI_BYTE;
    MPI_Status status; int n=0;
    MPI_Barrier(MPI_COMM_WORLD);
    MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,0,ASSIGN,MPI_COMM_WORLD,&status);
    MPI_Get_count(&status,datatype,&n);
    const Message assignment=decode(buf,n,o.packed);
    const int x1=assignment.fields[0],x2=assignment.fields[1],w=assignment.fields[2],h=assignment.fields[3];
    if (w<1 || h<1 || x1<0 || x1>x2 || x2>w) throw std::runtime_error("Ungueltige Feldzuweisung");
    for (int step=0;step<o.steps;++step) {
        // Wie in LifeClient aus Aufgabe 2: jede Zelle einzeln erfragen.
        const auto aliveAt=[&](int x,int y) {
            Message req; req.fields[0]=wrap(x,w); req.fields[1]=wrap(y,h); req.fields[2]=step;
            const int len=encode(req,buf,o.packed);
            MPI_Send(buf.data(),len,datatype,0,READ,MPI_COMM_WORLD);
            MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,0,READ,MPI_COMM_WORLD,&status);
            MPI_Get_count(&status,datatype,&n);
            return decode(buf,n,o.packed).value==1;
        };
        for (int y=0;y<h;++y) for (int x=x1;x<x2;++x) {
            int neighbors=0;
            for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx)
                if (dx || dy) neighbors+=aliveAt(x+dx,y+dy);
            const bool current=aliveAt(x,y);
            Message req; req.fields[0]=x; req.fields[1]=y; req.fields[2]=step;
            req.value=(neighbors==3 || (neighbors==2 && current));
            const int len=encode(req,buf,o.packed);
            MPI_Send(buf.data(),len,datatype,0,WRITE,MPI_COMM_WORLD);
            MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,0,WRITE,MPI_COMM_WORLD,&status);
            MPI_Get_count(&status,datatype,&n); decode(buf,n,o.packed);
        }
        Message barrier; barrier.fields[0]=step;
        const int len=encode(barrier,buf,o.packed);
        MPI_Send(buf.data(),len,datatype,0,STEP_BARRIER,MPI_COMM_WORLD);
        MPI_Recv(buf.data(),static_cast<int>(buf.size()),datatype,0,STEP_BARRIER,MPI_COMM_WORLD,&status);
        MPI_Get_count(&status,datatype,&n);
        const Message reply=decode(buf,n,o.packed);
        if (reply.fields[0]!=step+1 || bool(reply.value)!=(step+1==o.steps))
            throw std::runtime_error("Ungueltige Barrierenantwort");
    }
    MPI_Barrier(MPI_COMM_WORLD);
}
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
            if (rank==0) runServer(o,size-1); else runClient(o);
        }
        MPI_Finalize();
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"Rank "<<rank<<": "<<e.what()<<'\n';
        MPI_Abort(MPI_COMM_WORLD,1);
        return 1;
    }
}
