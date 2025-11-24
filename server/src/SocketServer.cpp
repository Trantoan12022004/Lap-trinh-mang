#include "SocketServer.h"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <thread>

SocketServer::SocketServer(const std::string& host, int port, int max_conn, int buf_size,
                           std::unique_ptr<DatabaseManager> database)
    : server_fd(-1), port(port), host(host), max_connections(max_conn),
      buffer_size(buf_size), running(false), db(std::move(database)) {
}

SocketServer::~SocketServer() {
    stop();
}

void SocketServer::setupSocket() {
    // Tạo socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        throw std::runtime_error("Failed to create socket");
    }
    
    // Set socket options
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        throw std::runtime_error("Failed to set socket options");
    }
    
    // Bind socket
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);
    
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        throw std::runtime_error("Failed to bind socket to port " + std::to_string(port));
    }
    
    // Listen
    if (listen(server_fd, max_connections) < 0) {
        throw std::runtime_error("Failed to listen on socket");
    }
    
    std::cout << "Server listening on " << host << ":" << port << std::endl;
}

void SocketServer::start() {
    if (running) {
        std::cout << "Server is already running" << std::endl;
        return;
    }
    
    setupSocket();
    running = true;
    
    std::cout << "Server started successfully. Waiting for connections..." << std::endl;
    
    while (running) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_socket = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        
        if (client_socket < 0) {
            if (running) {
                std::cerr << "Failed to accept connection" << std::endl;
            }
            continue;
        }
        
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        std::cout << "New connection from " << client_ip << ":" << ntohs(client_addr.sin_port) << std::endl;
        
        // Xử lý client trong thread riêng
        std::thread(&SocketServer::handleClient, this, client_socket).detach();
    }
}

void SocketServer::stop() {
    if (!running) return;
    
    running = false;
    if (server_fd != -1) {
        close(server_fd);
        server_fd = -1;
    }
    std::cout << "Server stopped." << std::endl;
}

void SocketServer::handleClient(int client_socket) {
    try {
        while (true) {
            std::string received_data = receiveData(client_socket);
            
            if (received_data.empty()) {
                break; // Client đã ngắt kết nối
            }
            
            // Parse JSON request
            json request = json::parse(received_data);
            
            // Process request
            json response = processRequest(request);
            
            // Send response
            std::string response_str = response.dump();
            if (!sendData(client_socket, response_str)) {
                break;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error handling client: " << e.what() << std::endl;
        json error_response = {
            {"success", false},
            {"error", e.what()}
        };
        sendData(client_socket, error_response.dump());
    }
    
    close(client_socket);
    std::cout << "Client disconnected." << std::endl;
}

std::string SocketServer::receiveData(int client_socket) {
    std::vector<char> buffer(buffer_size);
    std::string data;
    
    while (true) {
        int bytes_received = recv(client_socket, buffer.data(), buffer_size - 1, 0);
        
        if (bytes_received <= 0) {
            return ""; // Lỗi hoặc client đóng kết nối
        }
        
        buffer[bytes_received] = '\0';
        data.append(buffer.data(), bytes_received);
        
        // Kiểm tra xem có nhận đủ dữ liệu chưa (tìm dấu hiệu kết thúc)
        if (data.find('\n') != std::string::npos || bytes_received < buffer_size - 1) {
            break;
        }
    }
    
    return data;
}

bool SocketServer::sendData(int client_socket, const std::string& data) {
    std::string message = data + "\n";
    int total_sent = 0;
    int message_len = message.length();
    
    while (total_sent < message_len) {
        int bytes_sent = send(client_socket, message.c_str() + total_sent, 
                             message_len - total_sent, 0);
        
        if (bytes_sent <= 0) {
            return false;
        }
        
        total_sent += bytes_sent;
    }
    
    return true;
}

json SocketServer::processRequest(const json& request) {
    try {
        if (!request.contains("action")) {
            return {
                {"success", false},
                {"error", "Missing 'action' field in request"}
            };
        }
        
        std::string action = request["action"];
        
        if (handlers.find(action) == handlers.end()) {
            return {
                {"success", false},
                {"error", "Unknown action: " + action}
            };
        }
        
        // Gọi handler tương ứng
        return handlers[action](request, *db);
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Request processing failed: ") + e.what()}
        };
    }
}

void SocketServer::registerHandler(const std::string& action, RequestHandler handler) {
    handlers[action] = handler;
    std::cout << "Registered handler for action: " << action << std::endl;
}
