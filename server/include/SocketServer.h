#ifndef SOCKET_SERVER_H
#define SOCKET_SERVER_H

#include <string>
#include <netinet/in.h>
#include <nlohmann/json.hpp>
#include <functional>
#include <unordered_map>
#include <memory>
#include "DatabaseManager.h"

using json = nlohmann::json;
using RequestHandler = std::function<json(const json&, DatabaseManager&)>;

class SocketServer {
private:
    int server_fd;
    int port;
    std::string host;
    int max_connections;
    int buffer_size;
    bool running;
    
    std::unique_ptr<DatabaseManager> db;
    std::unordered_map<std::string, RequestHandler> handlers;
    
    void setupSocket();
    void handleClient(int client_socket);
    std::string receiveData(int client_socket);
    bool sendData(int client_socket, const std::string& data);

public:
    SocketServer(const std::string& host, int port, int max_conn, int buf_size,
                 std::unique_ptr<DatabaseManager> database);
    ~SocketServer();
    
    void registerHandler(const std::string& action, RequestHandler handler);
    void start();
    void stop();
    
    json processRequest(const json& request);
};

#endif // SOCKET_SERVER_H
