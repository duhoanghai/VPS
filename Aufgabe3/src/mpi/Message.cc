#include "mpi/Message.h"
#include <mpi.h>
#include <cstring>
#include <stdexcept>

namespace golmpi {
// Nur Serialisierung, KEINE Netzwerk-Abstraktionsschicht: MPI_Send und
// MPI_Recv stehen direkt im Server- bzw. Client-Code.
int capacity(bool packed) {
    // Homogen: native Integer-Darstellung plus ein Statusbyte.
    if (!packed) return 4*sizeof(int)+1;
    // Heterogen: MPI berechnet den Platz fuer die typisierten Daten.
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
    // position ist der Offset im gepackten Puffer.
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
}
