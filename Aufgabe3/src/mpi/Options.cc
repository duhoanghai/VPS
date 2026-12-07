#include "mpi/Options.h"
#include <stdexcept>

// Argumente auswerten und ungueltige Werte frueh erkennen.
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

