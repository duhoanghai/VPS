#include <taco/taco.h>
#include <taco/tacoMain.h>
#include "taco_life/Coordinator.h"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    // Pflicht: taco::init ist die erste Anweisung in main().
    // Nach init läuft nur Knoten 0 weiter; die anderen bearbeiten RMI.
    taco::init(argc, argv);

    try {
        const Options options = parseOptions(argc, argv);
        if (options.help) {
            printHelp(argv[0], true);
            return 0;
        }
        return runTaco(options);
    } catch (const std::exception& e) {
        std::cerr << "Fehler: " << e.what() << '\n';
        return 1;
    }
}
