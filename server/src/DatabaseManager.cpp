#include "DatabaseManager.h"
#include <iostream>
#include <stdexcept>

DatabaseManager::DatabaseManager(const std::string& dbname, const std::string& user,
                                 const std::string& password, const std::string& host, int port) {
    connection_string = "dbname=" + dbname + 
                       " user=" + user + 
                       " password=" + password + 
                       " hostaddr=" + host + 
                       " port=" + std::to_string(port);
}

DatabaseManager::~DatabaseManager() {
    disconnect();
}

bool DatabaseManager::connect() {
    try {
        conn = std::make_unique<pqxx::connection>(connection_string);
        if (conn->is_open()) {
            std::cout << "Connected to database successfully!" << std::endl;
            return true;
        }
    } catch (const std::exception& e) {
        std::cerr << "Database connection failed: " << e.what() << std::endl;
    }
    return false;
}

void DatabaseManager::disconnect() {
    if (conn && conn->is_open()) {
        conn->disconnect();
        std::cout << "Disconnected from database." << std::endl;
    }
}

bool DatabaseManager::isConnected() {
    return conn && conn->is_open();
}

pqxx::result DatabaseManager::executeQuery(const std::string& query) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    try {
        pqxx::work txn(*conn);
        pqxx::result result = txn.exec(query);
        txn.commit();
        return result;
    } catch (const std::exception& e) {
        std::cerr << "Query execution failed: " << e.what() << std::endl;
        throw;
    }
}

pqxx::result DatabaseManager::executeQuery(const std::string& query, 
                                           const std::vector<std::string>& params) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    try {
        pqxx::work txn(*conn);
        pqxx::result result = txn.exec_params(query, pqxx::prepare::make_dynamic_params(params));
        txn.commit();
        return result;
    } catch (const std::exception& e) {
        std::cerr << "Query execution failed: " << e.what() << std::endl;
        throw;
    }
}

bool DatabaseManager::executeNonQuery(const std::string& query) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    try {
        pqxx::work txn(*conn);
        txn.exec(query);
        txn.commit();
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Non-query execution failed: " << e.what() << std::endl;
        return false;
    }
}

bool DatabaseManager::executeNonQuery(const std::string& query, 
                                      const std::vector<std::string>& params) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    
    try {
        pqxx::work txn(*conn);
        txn.exec_params(query, pqxx::prepare::make_dynamic_params(params));
        txn.commit();
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Non-query execution failed: " << e.what() << std::endl;
        return false;
    }
}

std::string DatabaseManager::escapeString(const std::string& str) {
    if (!isConnected()) {
        throw std::runtime_error("Database not connected");
    }
    return conn->esc(str);
}
