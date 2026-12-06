#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

#include "sioms/web/ApiController.h"
#include "sioms/web/WebServer.h"

int main(int argc, char* argv[]) {
    std::string dataDir = "data";
    int port = 8080;
    std::string webDir = "web";

    if (argc > 1 && argv[1] != nullptr) {
        dataDir = argv[1];
    }
    if (argc > 2 && argv[2] != nullptr) {
        try {
            port = std::stoi(argv[2]);
        } catch (...) {
            std::cerr << "Invalid port: " << argv[2] << "\n";
            return 1;
        }
    }
    if (argc > 3 && argv[3] != nullptr) {
        webDir = argv[3];
    }

    if (!std::filesystem::exists(webDir)) {
        std::cerr << "Warning: web static folder not found at '" << webDir << "'\n";
    }

    auto controller = std::make_shared<sioms::web::ApiController>(dataDir);
    sioms::web::WebServer server(controller, webDir);

    std::cout << "SIOMS Web Server starting on http://localhost:" << port
              << " (data='" << dataDir << "', web='" << webDir << "')\n";
    std::cout.flush();
    if (!server.listen("0.0.0.0", port)) {
        std::cerr << "Failed to bind HTTP server on port " << port << "\n";
        return 1;
    }
    return 0;
}
