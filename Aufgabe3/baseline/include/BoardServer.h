#ifndef BOARDSERVER_H
#define BOARDSERVER_H
#include "board/Board.h"
#include "Network.h"
#include <vector>
class BoardServer {
public:
    BoardServer(IPNetwork*,int,Board*,Board*,int=0);
    void start();
    Board* finalBoard() const{return current_;}
    int completedSteps() const{return timestep_;}
private:
    struct ClientInfo {uint32_t token=0;bool arrived=false,quit=false;IPAddress address;Message pending;};
    IPNetwork* net_;Board* current_;Board* next_;int expected_,timestep_=0,maxsteps_;size_t width_=0,height_=0;
    std::vector<ClientInfo> clients_;
    int findClient(uint32_t) const;bool allArrived() const;bool allQuit() const;void notifyAll(ResultCode);
    bool process(const IPAddress&,const Message&,Message&,bool&);
};
#endif
