#ifndef VPS_MPI_OPTIONS_H
#define VPS_MPI_OPTIONS_H
#include <string>

// Gemeinsame Kommandozeilenparameter aller MPI-Prozesse.
struct Options {
    bool packed=false, help=false;
    int width=20, height=20, steps=10;
    unsigned seed=42;
    std::string input, output="mpi.rle";
};
Options parse(int argc, char** argv);
#endif
