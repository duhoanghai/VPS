#ifndef BASELINE_NETWORK_H
#define BASELINE_NETWORK_H
#include <cstdint>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <strings.h>
#include <cassert>
// Nachrichtenformat aus Aufgabe 2. Nur fuer UDP/TCP-Vergleich.
enum MessageType : uint32_t { LOGON=1, READ=2, WRITE=3, BARRIER=4, QUIT=5, RESPONSE=6 };
enum ResultCode : uint32_t { OK=0, WAIT=1, FINISHED=2, FAILURE=3 };
struct Message {
    uint32_t type=0, sequence=0, timestep=0, token=0, clientId=0;
    int32_t x=0,y=0,value=0,x1=0,x2=0,y1=0,y2=0,width=0,height=0;
    uint32_t status=OK;
};
class IPAddress: public sockaddr_in {
public:
    IPAddress() { bzero(static_cast<sockaddr_in*>(this),sizeof(sockaddr_in)); }
    explicit IPAddress(short port):IPAddress() { sin_family=AF_INET;sin_addr.s_addr=INADDR_ANY;sin_port=htons(port); }
    IPAddress(const char* host,short port):IPAddress() {
        hostent* hp=gethostbyname(host);assert(hp!=0);
        bcopy(hp->h_addr,&sin_addr,hp->h_length);sin_family=AF_INET;sin_port=htons(port);
    }
    bool operator==(const IPAddress& o) const {return o.sin_port==sin_port && o.sin_addr.s_addr==sin_addr.s_addr;}
};
class IPNetwork {
public:
    typedef IPAddress Server; typedef IPAddress Client;
    virtual ~IPNetwork() {}
    virtual ssize_t request(const Server&,void*,size_t,void*,size_t,int timeout=5)=0;
    virtual ssize_t receive(Client&,void*,size_t)=0;
    virtual ssize_t reply(const Client&,void*,size_t)=0;
    virtual bool isConnectionOriented() const=0;
protected: int sockfd=-1;
};
class UDPNetwork:public IPNetwork {
public:
    explicit UDPNetwork(short port); UDPNetwork(); ~UDPNetwork() override;
    ssize_t request(const Server&,void*,size_t,void*,size_t,int timeout=5) override;
    ssize_t receive(Client&,void*,size_t) override;
    ssize_t reply(const Client&,void*,size_t) override;
    bool isConnectionOriented() const override {return false;}
};
class TCPNetwork:public IPNetwork {
public:
    explicit TCPNetwork(short port); TCPNetwork(); ~TCPNetwork() override;
    ssize_t request(const Server&,void*,size_t,void*,size_t,int timeout=5) override;
    ssize_t receive(Client&,void*,size_t) override;
    ssize_t reply(const Client&,void*,size_t) override;
    bool isConnectionOriented() const override {return true;}
private: int connection_=-1;
};
#endif
