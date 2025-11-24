#include "Logger.h"

Logger::Logger(DatabaseManager& database) : db(database) {}

void Logger::logAction(const std::string& user_id, const std::string& action_type,
                      const std::string& group_id, const std::string& target_id,
                      const std::string& description) {
    try {
        std::string query = "INSERT INTO action_logs (user_id, action_type, group_id, target_id, description) "
                          "VALUES ('" + db.escapeString(user_id) + "', '" + 
                          db.escapeString(action_type) + "', ";
        
        if (group_id.empty()) {
            query += "NULL, ";
        } else {
            query += "'" + db.escapeString(group_id) + "', ";
        }
        
        if (target_id.empty()) {
            query += "NULL, ";
        } else {
            query += "'" + db.escapeString(target_id) + "', ";
        }
        
        query += "'" + db.escapeString(description) + "')";
        
        db.executeNonQuery(query);
    } catch (const std::exception& e) {
        // Log failed, but don't crash the application
    }
}

json Logger::getActionLogs(const std::string& user_id, int limit) {
    try {
        std::string query = "SELECT log_id, user_id, action_type, group_id, target_id, "
                          "description, created_at FROM action_logs "
                          "WHERE user_id = '" + db.escapeString(user_id) + "' "
                          "ORDER BY created_at DESC LIMIT " + std::to_string(limit);
        
        auto result = db.executeQuery(query);
        
        json logs = json::array();
        for (const auto& row : result) {
            json log = {
                {"log_id", row["log_id"].as<std::string>()},
                {"user_id", row["user_id"].as<std::string>()},
                {"action_type", row["action_type"].as<std::string>()},
                {"description", row["description"].as<std::string>()},
                {"created_at", row["created_at"].as<std::string>()}
            };
            
            if (!row["group_id"].is_null()) {
                log["group_id"] = row["group_id"].as<std::string>();
            }
            
            if (!row["target_id"].is_null()) {
                log["target_id"] = row["target_id"].as<std::string>();
            }
            
            logs.push_back(log);
        }
        
        return {
            {"success", true},
            {"logs", logs}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to get logs: ") + e.what()}
        };
    }
}

json Logger::getGroupLogs(const std::string& group_id, int limit) {
    try {
        std::string query = "SELECT log_id, user_id, action_type, group_id, target_id, "
                          "description, created_at FROM action_logs "
                          "WHERE group_id = '" + db.escapeString(group_id) + "' "
                          "ORDER BY created_at DESC LIMIT " + std::to_string(limit);
        
        auto result = db.executeQuery(query);
        
        json logs = json::array();
        for (const auto& row : result) {
            json log = {
                {"log_id", row["log_id"].as<std::string>()},
                {"user_id", row["user_id"].as<std::string>()},
                {"action_type", row["action_type"].as<std::string>()},
                {"group_id", row["group_id"].as<std::string>()},
                {"description", row["description"].as<std::string>()},
                {"created_at", row["created_at"].as<std::string>()}
            };
            
            if (!row["target_id"].is_null()) {
                log["target_id"] = row["target_id"].as<std::string>();
            }
            
            logs.push_back(log);
        }
        
        return {
            {"success", true},
            {"logs", logs}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to get logs: ") + e.what()}
        };
    }
}
