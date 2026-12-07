#include "mpi/Options.h"
#include <stdexcept>

Options parse(int argc, char** argv) {
    Options options;

    // Jedes Argument ausser --help benoetigt einen Wert.
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--help" || argument == "-h") {
            options.help = true;
            return options;
        }
        if (++i == argc) {
            throw std::invalid_argument("Wert fehlt fuer " + argument);
        }
        const std::string value = argv[i];

        if (argument == "--mode") {
            if (value != "byte" && value != "packed") {
                throw std::invalid_argument("Modus: byte oder packed");
            }
            options.packed = (value == "packed");
        } else if (argument == "--width") {
            options.width = std::stoi(value);
        } else if (argument == "--height") {
            options.height = std::stoi(value);
        } else if (argument == "--steps") {
            options.steps = std::stoi(value);
        } else if (argument == "--seed") {
            options.seed = static_cast<unsigned>(std::stoul(value));
        } else if (argument == "--input") {
            options.input = value;
        } else if (argument == "--output") {
            options.output = value;
        } else {
            throw std::invalid_argument("Unbekanntes Argument: " + argument);
        }
    }

    if (options.width < 1 || options.height < 1 || options.steps < 1) {
        throw std::invalid_argument("Breite, Hoehe und Schritte muessen positiv sein");
    }
    return options;
}
