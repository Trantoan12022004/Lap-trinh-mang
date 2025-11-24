#include "FolderHandlers.h"
#include "AuthHandlers.h"
#include "GroupHandlers.h"
#include <uuid/uuid.h>

namespace FolderHandlers {

std::string generateUUID() {
    uuid_t uuid;
    uuid_generate(uuid);
    char uuid_str[37];
    uuid_unparse(uuid, uuid_str);
    return std::string(uuid_str);
}

json handleCreateFolder(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("group_id") || 
            !request.contains("folder_name")) {
            return {
                {"success", false},
                {"error", "Missing required fields"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string group_id = request["group_id"];
        std::string folder_name = request["folder_name"];
        std::string parent_id = request.value("parent_id", "");
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        if (!GroupHandlers::isGroupMember(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "You are not a member of this group"}
            };
        }
        
        std::string query;
        if (parent_id.empty()) {
            query = "INSERT INTO folders (group_id, parent_id, folder_name, created_by) "
                   "VALUES ('" + db.escapeString(group_id) + "', NULL, '" + 
                   db.escapeString(folder_name) + "', '" + user_id + "') "
                   "RETURNING folder_id";
        } else {
            query = "INSERT INTO folders (group_id, parent_id, folder_name, created_by) "
                   "VALUES ('" + db.escapeString(group_id) + "', '" + 
                   db.escapeString(parent_id) + "', '" + 
                   db.escapeString(folder_name) + "', '" + user_id + "') "
                   "RETURNING folder_id";
        }
        
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Failed to create folder"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Folder created successfully"},
            {"folder_id", result[0]["folder_id"].as<std::string>()}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to create folder: ") + e.what()}
        };
    }
}

json handleListFolderContent(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("folder_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string folder_id = request["folder_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        // Get group_id from folder
        std::string get_group = "SELECT group_id FROM folders WHERE folder_id = '" + 
                               db.escapeString(folder_id) + "'";
        auto group_result = db.executeQuery(get_group);
        
        if (group_result.empty()) {
            return {
                {"success", false},
                {"error", "Folder not found"}
            };
        }
        
        std::string group_id = group_result[0]["group_id"].as<std::string>();
        
        if (!GroupHandlers::isGroupMember(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "You don't have permission to access this folder"}
            };
        }
        
        // Get subfolders
        std::string folder_query = "SELECT folder_id, folder_name, created_by, created_at "
                                  "FROM folders WHERE parent_id = '" + 
                                  db.escapeString(folder_id) + "' ORDER BY folder_name";
        auto folder_result = db.executeQuery(folder_query);
        
        json folders = json::array();
        for (const auto& row : folder_result) {
            folders.push_back({
                {"folder_id", row["folder_id"].as<std::string>()},
                {"folder_name", row["folder_name"].as<std::string>()},
                {"created_by", row["created_by"].as<std::string>()},
                {"created_at", row["created_at"].as<std::string>()},
                {"type", "folder"}
            });
        }
        
        // Get files
        std::string file_query = "SELECT file_id, file_name, file_size, mime_type, "
                               "uploaded_by, created_at FROM files "
                               "WHERE folder_id = '" + db.escapeString(folder_id) + "' "
                               "ORDER BY file_name";
        auto file_result = db.executeQuery(file_query);
        
        json files = json::array();
        for (const auto& row : file_result) {
            files.push_back({
                {"file_id", row["file_id"].as<std::string>()},
                {"file_name", row["file_name"].as<std::string>()},
                {"file_size", row["file_size"].as<long>()},
                {"mime_type", row["mime_type"].as<std::string>()},
                {"uploaded_by", row["uploaded_by"].as<std::string>()},
                {"created_at", row["created_at"].as<std::string>()},
                {"type", "file"}
            });
        }
        
        return {
            {"success", true},
            {"folders", folders},
            {"files", files}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to list folder content: ") + e.what()}
        };
    }
}

json handleRenameFolder(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("folder_id") || 
            !request.contains("new_name")) {
            return {
                {"success", false},
                {"error", "Missing required fields"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string folder_id = request["folder_id"];
        std::string new_name = request["new_name"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        std::string query = "UPDATE folders SET folder_name = '" + 
                          db.escapeString(new_name) + 
                          "' WHERE folder_id = '" + db.escapeString(folder_id) + "'";
        
        if (!db.executeNonQuery(query)) {
            return {
                {"success", false},
                {"error", "Failed to rename folder"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Folder renamed successfully"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to rename folder: ") + e.what()}
        };
    }
}

json handleDeleteFolder(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("folder_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string folder_id = request["folder_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        // Delete all files in folder (cascade will handle subfolders)
        std::string delete_files = "DELETE FROM files WHERE folder_id = '" + 
                                  db.escapeString(folder_id) + "'";
        db.executeNonQuery(delete_files);
        
        // Delete folder (will cascade to subfolders)
        std::string query = "DELETE FROM folders WHERE folder_id = '" + 
                          db.escapeString(folder_id) + "'";
        
        if (!db.executeNonQuery(query)) {
            return {
                {"success", false},
                {"error", "Failed to delete folder"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Folder deleted successfully"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to delete folder: ") + e.what()}
        };
    }
}

json handleCopyFolder(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("folder_id") || 
            !request.contains("target_parent_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string folder_id = request["folder_id"];
        std::string target_parent_id = request["target_parent_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        // Get folder info
        std::string get_folder = "SELECT folder_name, group_id FROM folders WHERE folder_id = '" + 
                               db.escapeString(folder_id) + "'";
        auto result = db.executeQuery(get_folder);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Folder not found"}
            };
        }
        
        std::string folder_name = result[0]["folder_name"].as<std::string>();
        std::string group_id = result[0]["group_id"].as<std::string>();
        
        // Create new folder
        std::string new_folder_id = generateUUID();
        std::string query = "INSERT INTO folders (folder_id, group_id, parent_id, folder_name, created_by) "
                          "VALUES ('" + new_folder_id + "', '" + group_id + "', '" + 
                          db.escapeString(target_parent_id) + "', '" + 
                          db.escapeString(folder_name) + "', '" + user_id + "')";
        
        if (!db.executeNonQuery(query)) {
            return {
                {"success", false},
                {"error", "Failed to copy folder"}
            };
        }
        
        // Note: This is a simple copy, doesn't recursively copy subfolders/files
        // A complete implementation would need recursive copying
        
        return {
            {"success", true},
            {"message", "Folder copied successfully"},
            {"new_folder_id", new_folder_id}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to copy folder: ") + e.what()}
        };
    }
}

json handleMoveFolder(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("folder_id") || 
            !request.contains("target_parent_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string folder_id = request["folder_id"];
        std::string target_parent_id = request["target_parent_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        std::string query = "UPDATE folders SET parent_id = '" + 
                          db.escapeString(target_parent_id) + 
                          "' WHERE folder_id = '" + db.escapeString(folder_id) + "'";
        
        if (!db.executeNonQuery(query)) {
            return {
                {"success", false},
                {"error", "Failed to move folder"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Folder moved successfully"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to move folder: ") + e.what()}
        };
    }
}

} // namespace FolderHandlers
