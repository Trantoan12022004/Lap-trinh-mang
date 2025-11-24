#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <pqxx/pqxx>
#include <string>
#include <memory>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class DatabaseManager {
private:
    std::unique_ptr<pqxx::connection> conn;
    std::string connection_string;

public:
    DatabaseManager(const std::string& dbname, const std::string& user,
                   const std::string& password, const std::string& host, int port);
    ~DatabaseManager();

    bool connect();
    void disconnect();
    bool isConnected();
    
    // Execute query và trả về kết quả
    pqxx::result executeQuery(const std::string& query);
    pqxx::result executeQuery(const std::string& query, const std::vector<std::string>& params);
    
    // Execute non-query (INSERT, UPDATE, DELETE)
    bool executeNonQuery(const std::string& query);
    bool executeNonQuery(const std::string& query, const std::vector<std::string>& params);
    
    // Helper functions
    std::string escapeString(const std::string& str);
};

#endif // DATABASE_MANAGER_H
