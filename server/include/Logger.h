#ifndef LOGGER_H
#define LOGGER_H

#include <nlohmann/json.hpp>
#include "DatabaseManager.h"

using json = nlohmann::json;

class Logger {
private:
    DatabaseManager& db;

public:
    Logger(DatabaseManager& database);
    
    void logAction(const std::string& user_id, const std::string& action_type,
                   const std::string& group_id, const std::string& target_id,
                   const std::string& description);
    
    json getActionLogs(const std::string& user_id, int limit = 100);
    json getGroupLogs(const std::string& group_id, int limit = 100);
};

#endif // LOGGER_H
