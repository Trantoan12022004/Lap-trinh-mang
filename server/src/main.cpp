#include "SocketServer.h"
#include "DatabaseManager.h"
#include "AuthHandlers.h"
#include "GroupHandlers.h"
#include "FileHandlers.h"
#include "FolderHandlers.h"
#include "Logger.h"
#include <iostream>
#include <fstream>
#include <signal.h>

SocketServer* g_server = nullptr;

void signalHandler(int signum) {
    std::cout << "\nInterrupt signal (" << signum << ") received.\n";
    if (g_server) {
        g_server->stop();
    }
    exit(signum);
}

json loadConfig(const std::string& config_file) {
    std::ifstream file(config_file);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open config file: " + config_file);
    }
    
    json config;
    file >> config;
    return config;
}

int main(int argc, char* argv[]) {
    try {
        std::cout << "=== File Share Server ===" << std::endl;
        
        // Load configuration
        std::string config_path = "config.json";
        if (argc > 1) {
            config_path = argv[1];
        }
        
        std::cout << "Loading configuration from: " << config_path << std::endl;
        json config = loadConfig(config_path);
        
        // Database configuration
        std::string dbname = config["database"]["dbname"];
        std::string user = config["database"]["user"];
        std::string password = config["database"]["password"];
        std::string host = config["database"]["host"];
        int db_port = config["database"]["port"];
        
        // Server configuration
        std::string server_host = config["server"]["host"];
        int server_port = config["server"]["port"];
        int max_connections = config["server"]["max_connections"];
        int buffer_size = config["server"]["buffer_size"];
        
        // Create database manager
        auto db = std::make_unique<DatabaseManager>(dbname, user, password, host, db_port);
        
        if (!db->connect()) {
            std::cerr << "Failed to connect to database!" << std::endl;
            return 1;
        }
        
        // Create socket server
        auto server = std::make_unique<SocketServer>(server_host, server_port, 
                                                     max_connections, buffer_size,
                                                     std::move(db));
        g_server = server.get();
        
        // Register signal handler
        signal(SIGINT, signalHandler);
        signal(SIGTERM, signalHandler);
        
        // Register all handlers
        std::cout << "Registering request handlers..." << std::endl;
        
        // Authentication handlers
        server->registerHandler("register", AuthHandlers::handleRegister);
        server->registerHandler("login", AuthHandlers::handleLogin);
        server->registerHandler("logout", AuthHandlers::handleLogout);
        server->registerHandler("verify_session", AuthHandlers::handleVerifySession);
        server->registerHandler("get_user_info", AuthHandlers::handleGetUserInfo);
        server->registerHandler("update_user", AuthHandlers::handleUpdateUser);
        
        // Group handlers
        server->registerHandler("create_group", GroupHandlers::handleCreateGroup);
        server->registerHandler("list_groups", GroupHandlers::handleListGroups);
        server->registerHandler("get_group_info", GroupHandlers::handleGetGroupInfo);
        server->registerHandler("list_group_members", GroupHandlers::handleListGroupMembers);
        server->registerHandler("request_join_group", GroupHandlers::handleRequestJoinGroup);
        server->registerHandler("approve_join_request", GroupHandlers::handleApproveJoinRequest);
        server->registerHandler("reject_join_request", GroupHandlers::handleRejectJoinRequest);
        server->registerHandler("invite_to_group", GroupHandlers::handleInviteToGroup);
        server->registerHandler("accept_invite", GroupHandlers::handleAcceptInvite);
        server->registerHandler("reject_invite", GroupHandlers::handleRejectInvite);
        server->registerHandler("leave_group", GroupHandlers::handleLeaveGroup);
        server->registerHandler("remove_member", GroupHandlers::handleRemoveMember);
        
        // File handlers
        server->registerHandler("upload_file", FileHandlers::handleUploadFile);
        server->registerHandler("download_file", FileHandlers::handleDownloadFile);
        server->registerHandler("list_files", FileHandlers::handleListFiles);
        server->registerHandler("rename_file", FileHandlers::handleRenameFile);
        server->registerHandler("delete_file", FileHandlers::handleDeleteFile);
        server->registerHandler("copy_file", FileHandlers::handleCopyFile);
        server->registerHandler("move_file", FileHandlers::handleMoveFile);
        
        // Folder handlers
        server->registerHandler("create_folder", FolderHandlers::handleCreateFolder);
        server->registerHandler("list_folder_content", FolderHandlers::handleListFolderContent);
        server->registerHandler("rename_folder", FolderHandlers::handleRenameFolder);
        server->registerHandler("delete_folder", FolderHandlers::handleDeleteFolder);
        server->registerHandler("copy_folder", FolderHandlers::handleCopyFolder);
        server->registerHandler("move_folder", FolderHandlers::handleMoveFolder);
        
        std::cout << "All handlers registered successfully!" << std::endl;
        std::cout << "Starting server..." << std::endl;
        
        // Start server
        server->start();
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
