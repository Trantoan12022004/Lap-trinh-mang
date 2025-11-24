#include "AuthHandlers.h"
#include <openssl/sha.h>
#include <uuid/uuid.h>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <random>

namespace AuthHandlers {

std::string hashPassword(const std::string& password) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)password.c_str(), password.length(), hash);
    
    std::stringstream ss;
    for(int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
    }
    return ss.str();
}

bool verifyPassword(const std::string& password, const std::string& hash) {
    return hashPassword(password) == hash;
}

std::string generateSessionToken() {
    uuid_t uuid;
    uuid_generate(uuid);
    char uuid_str[37];
    uuid_unparse(uuid, uuid_str);
    return std::string(uuid_str);
}

std::string getUserIdFromSession(const std::string& session_id, DatabaseManager& db) {
    try {
        std::string query = "SELECT user_id FROM sessions WHERE session_id = '" + 
                          db.escapeString(session_id) + "' AND expires_at > NOW()";
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return "";
        }
        
        return result[0]["user_id"].as<std::string>();
    } catch (const std::exception& e) {
        return "";
    }
}

bool checkUserRole(const std::string& user_id, const std::string& required_role, DatabaseManager& db) {
    try {
        std::string query = "SELECT role FROM users WHERE user_id = '" + 
                          db.escapeString(user_id) + "'";
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return false;
        }
        
        std::string role = result[0]["role"].as<std::string>();
        return role == required_role || role == "ADMIN";
    } catch (const std::exception& e) {
        return false;
    }
}

json handleRegister(const json& request, DatabaseManager& db) {
    try {
        // Validate input
        if (!request.contains("username") || !request.contains("email") || !request.contains("password")) {
            return {
                {"success", false},
                {"error", "Missing required fields: username, email, password"}
            };
        }
        
        std::string username = request["username"];
        std::string email = request["email"];
        std::string password = request["password"];
        
        // Hash password
        std::string password_hash = hashPassword(password);
        
        // Insert user
        std::string query = "INSERT INTO users (username, email, password_hash, role) "
                          "VALUES ('" + db.escapeString(username) + "', '" + 
                          db.escapeString(email) + "', '" + 
                          db.escapeString(password_hash) + "', 'USER') "
                          "RETURNING user_id";
        
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Failed to create user"}
            };
        }
        
        std::string user_id = result[0]["user_id"].as<std::string>();
        
        return {
            {"success", true},
            {"message", "User registered successfully"},
            {"user_id", user_id}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Registration failed: ") + e.what()}
        };
    }
}

json handleLogin(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("username") || !request.contains("password")) {
            return {
                {"success", false},
                {"error", "Missing required fields: username, password"}
            };
        }
        
        std::string username = request["username"];
        std::string password = request["password"];
        
        // Get user
        std::string query = "SELECT user_id, password_hash, role FROM users WHERE username = '" + 
                          db.escapeString(username) + "'";
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Invalid username or password"}
            };
        }
        
        std::string user_id = result[0]["user_id"].as<std::string>();
        std::string password_hash = result[0]["password_hash"].as<std::string>();
        std::string role = result[0]["role"].as<std::string>();
        
        // Verify password
        if (!verifyPassword(password, password_hash)) {
            return {
                {"success", false},
                {"error", "Invalid username or password"}
            };
        }
        
        // Create session
        std::string session_id = generateSessionToken();
        std::string refresh_token = generateSessionToken();
        std::string user_agent = request.value("user_agent", "");
        std::string ip_address = request.value("ip_address", "");
        
        std::string insert_session = "INSERT INTO sessions (session_id, user_id, refresh_token, "
                                    "user_agent, ip_address, expires_at) "
                                    "VALUES ('" + db.escapeString(session_id) + "', '" + 
                                    user_id + "', '" + 
                                    db.escapeString(refresh_token) + "', '" + 
                                    db.escapeString(user_agent) + "', '" + 
                                    db.escapeString(ip_address) + "', "
                                    "NOW() + INTERVAL '60 minutes')";
        
        if (!db.executeNonQuery(insert_session)) {
            return {
                {"success", false},
                {"error", "Failed to create session"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Login successful"},
            {"session_id", session_id},
            {"user_id", user_id},
            {"role", role}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Login failed: ") + e.what()}
        };
    }
}

json handleLogout(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id")) {
            return {
                {"success", false},
                {"error", "Missing session_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        
        std::string query = "DELETE FROM sessions WHERE session_id = '" + 
                          db.escapeString(session_id) + "'";
        
        db.executeNonQuery(query);
        
        return {
            {"success", true},
            {"message", "Logged out successfully"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Logout failed: ") + e.what()}
        };
    }
}

json handleVerifySession(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id")) {
            return {
                {"success", false},
                {"error", "Missing session_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = getUserIdFromSession(session_id, db);
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        return {
            {"success", true},
            {"valid", true},
            {"user_id", user_id}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Session verification failed: ") + e.what()}
        };
    }
}

json handleGetUserInfo(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id")) {
            return {
                {"success", false},
                {"error", "Missing session_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = getUserIdFromSession(session_id, db);
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        std::string query = "SELECT user_id, username, email, role, created_at FROM users "
                          "WHERE user_id = '" + db.escapeString(user_id) + "'";
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "User not found"}
            };
        }
        
        return {
            {"success", true},
            {"user", {
                {"user_id", result[0]["user_id"].as<std::string>()},
                {"username", result[0]["username"].as<std::string>()},
                {"email", result[0]["email"].as<std::string>()},
                {"role", result[0]["role"].as<std::string>()},
                {"created_at", result[0]["created_at"].as<std::string>()}
            }}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to get user info: ") + e.what()}
        };
    }
}

json handleUpdateUser(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id")) {
            return {
                {"success", false},
                {"error", "Missing session_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = getUserIdFromSession(session_id, db);
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        std::string query = "UPDATE users SET updated_at = NOW()";
        
        if (request.contains("email")) {
            query += ", email = '" + db.escapeString(request["email"].get<std::string>()) + "'";
        }
        
        if (request.contains("password")) {
            std::string new_hash = hashPassword(request["password"]);
            query += ", password_hash = '" + db.escapeString(new_hash) + "'";
        }
        
        query += " WHERE user_id = '" + db.escapeString(user_id) + "'";
        
        if (!db.executeNonQuery(query)) {
            return {
                {"success", false},
                {"error", "Failed to update user"}
            };
        }
        
        return {
            {"success", true},
            {"message", "User updated successfully"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to update user: ") + e.what()}
        };
    }
}

} // namespace AuthHandlers
