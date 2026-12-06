#include <iostream>
#include <string>

#include "sioms/ui/Application.h"
#include "sioms/ui/ConsoleIO.h"
#include "sioms/ui/Theme.h"

int main(int argc, char* argv[]) {
    sioms::Theme::initialize(false);
    std::string dataDir = "data";
    if (argc > 1 && argv[1] != nullptr) {
        dataDir = argv[1];
    }
    sioms::ConsoleIO io(std::cin, std::cout);
    try {
        sioms::Application app(dataDir, io);
        app.run();
    } catch (const std::exception& ex) {
        io.printError(std::string("Fatal application error: ") + ex.what());
        return 1;
    }
    return 0;
}
