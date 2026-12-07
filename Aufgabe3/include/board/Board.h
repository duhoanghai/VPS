#ifndef BOARD_H
#define BOARD_H

#include <sys/types.h>

enum life_status_t {invalid,dead,alive};

// Vorgabe aus Aufgabe 2: abstraktes Interface fuer ein Spielfeld.
class Board {
public:
    Board(unsigned width, unsigned height) : width(width), height(height) {}
    virtual ~Board() {}
    virtual enum life_status_t readPos(size_t x,size_t y)=0;
    virtual void setPos(size_t x,size_t y,enum life_status_t status)=0;
    void getDimension(size_t &dimX, size_t &dimY) { dimX=width; dimY=height; }
protected:
    size_t width;
    size_t height;
};
#endif
