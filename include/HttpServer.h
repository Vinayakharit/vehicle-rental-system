#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H
#include <string>
#include <map>
#include <mutex>
#include "Database.h"

// Replaces the console Application class: exposes the business logic as a REST API.
class HttpServer {
    Database& db;
    std::mutex dbMutex;                   // one request at a time touches the Database
    std::map<std::string, int> sessions;  // token -> user id (kept in memory)
    std::string webDir;
    int port;
public:
    HttpServer(Database& db, const std::string& webDir = "web", int port = 8080);
    void run();
private:
    std::string newToken();
    friend struct Routes;
};

#endif
