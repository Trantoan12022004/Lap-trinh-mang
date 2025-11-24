#ifndef AUTH_HANDLERS_H
#define AUTH_HANDLERS_H

#include <nlohmann/json.hpp>
#include "DatabaseManager.h"

using json = nlohmann::json;

namespace AuthHandlers {
    // Đăng ký tài khoản
    json handleRegister(const json& request, DatabaseManager& db);
    
    // Đăng nhập
    json handleLogin(const json& request, DatabaseManager& db);
    
    // Đăng xuất
    json handleLogout(const json& request, DatabaseManager& db);
    
    // Xác thực session
    json handleVerifySession(const json& request, DatabaseManager& db);
    
    // Lấy thông tin user
    json handleGetUserInfo(const json& request, DatabaseManager& db);
    
    // Cập nhật thông tin user
    json handleUpdateUser(const json& request, DatabaseManager& db);
    
    // Helper functions
    std::string hashPassword(const std::string& password);
    bool verifyPassword(const std::string& password, const std::string& hash);
    std::string generateSessionToken();
    std::string getUserIdFromSession(const std::string& session_id, DatabaseManager& db);
    bool checkUserRole(const std::string& user_id, const std::string& required_role, DatabaseManager& db);
}

#endif // AUTH_HANDLERS_H
