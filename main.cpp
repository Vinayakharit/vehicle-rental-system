// Vehicle Rental Management System - entry point
// Loads the data files and starts the HTTP server that serves the API and the web pages.
#include <iostream>
#include <cstdlib>
#include "Database.h"
#include "HttpServer.h"

int main(int argc, char* argv[]) {
    int port = 8080;
    if (argc > 1) port = std::atoi(argv[1]);
    try {
        Database db("data");
        db.load();
        HttpServer server(db, "web", port);
        server.run();
    } catch (const Error& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
