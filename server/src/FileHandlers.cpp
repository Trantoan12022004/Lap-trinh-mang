#include "FileHandlers.h"
#include "AuthHandlers.h"
#include "GroupHandlers.h"
#include <fstream>
#include <iostream>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <unistd.h>
#include <uuid/uuid.h>
#include <cstring>
#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/buffer.h>

// Helper functions for directory operations
namespace {
    bool createDirectories(const std::string& path) {
        std::string currentPath;
        for (size_t i = 0; i < path.length(); ++i) {
            if (path[i] == '/' || i == path.length() - 1) {
                if (i == path.length() - 1 && path[i] != '/') {
                    currentPath += path[i];
                }
                if (!currentPath.empty() && currentPath != "/") {
                    struct stat st;
                    if (stat(currentPath.c_str(), &st) != 0) {
                        if (mkdir(currentPath.c_str(), 0755) != 0 && errno != EEXIST) {
                            return false;
                        }
                    }
                }
                if (i < path.length() - 1) {
                    currentPath += path[i];
                }
            } else {
                currentPath += path[i];
            }
        }
        return true;
    }

    bool pathExists(const std::string& path) {
        struct stat st;
        return stat(path.c_str(), &st) == 0;
    }

    bool removeDirectory(const std::string& path) {
        DIR* dir = opendir(path.c_str());
        if (!dir) {
            return remove(path.c_str()) == 0;
        }

        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }
            std::string fullPath = path + "/" + entry->d_name;
            if (entry->d_type == DT_DIR) {
                removeDirectory(fullPath);
            } else {
                remove(fullPath.c_str());
            }
        }
        closedir(dir);
        return rmdir(path.c_str()) == 0;
    }

    void copyDirectoryRecursive(const std::string& src, const std::string& dst) {
        createDirectories(dst);
        DIR* dir = opendir(src.c_str());
        if (!dir) return;

        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }
            std::string srcPath = src + "/" + entry->d_name;
            std::string dstPath = dst + "/" + entry->d_name;
            
            if (entry->d_type == DT_DIR) {
                copyDirectoryRecursive(srcPath, dstPath);
            } else {
                std::ifstream srcFile(srcPath, std::ios::binary);
                std::ofstream dstFile(dstPath, std::ios::binary);
                dstFile << srcFile.rdbuf();
            }
        }
        closedir(dir);
    }
}

namespace FileHandlers {

// Base64 decode function
std::string base64Decode(const std::string& encoded) {
    BIO *bio, *b64;
    int decodeLen = encoded.length();
    std::vector<unsigned char> buffer(decodeLen);
    
    bio = BIO_new_mem_buf(encoded.data(), -1);
    b64 = BIO_new(BIO_f_base64());
    bio = BIO_push(b64, bio);
    
    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);
    int length = BIO_read(bio, buffer.data(), decodeLen);
    BIO_free_all(bio);
    
    if (length < 0) {
        throw std::runtime_error("Failed to decode base64");
    }
    
    return std::string(buffer.begin(), buffer.begin() + length);
}

// Base64 encode function
std::string base64Encode(const std::string& input) {
    BIO *bio, *b64;
    BUF_MEM *bufferPtr;
    
    b64 = BIO_new(BIO_f_base64());
    bio = BIO_new(BIO_s_mem());
    bio = BIO_push(b64, bio);
    
    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);
    BIO_write(bio, input.data(), input.length());
    BIO_flush(bio);
    BIO_get_mem_ptr(bio, &bufferPtr);
    
    std::string result(bufferPtr->data, bufferPtr->length);
    BIO_free_all(bio);
    
    return result;
}

std::string generateUUID() {
    uuid_t uuid;
    uuid_generate(uuid);
    char uuid_str[37];
    uuid_unparse(uuid, uuid_str);
    return std::string(uuid_str);
}

std::string saveFileChunk(const std::string& file_id, const std::string& data, 
                         int chunk_index, const std::string& storage_path) {
    try {
        std::cout << "[INFO] Saving chunk " << chunk_index << " for file " << file_id 
                  << ", size: " << data.length() << " bytes" << std::endl;
        
        std::string dir = storage_path + "/" + file_id;
        if (!createDirectories(dir)) {
            std::cerr << "[ERROR] Failed to create directory: " << dir << std::endl;
            throw std::runtime_error("Failed to create directory");
        }
        
        std::string chunk_file = dir + "/chunk_" + std::to_string(chunk_index);
        std::cout << "[INFO] Writing to file: " << chunk_file << std::endl;
        
        std::ofstream out(chunk_file, std::ios::binary | std::ios::app);
        if (!out) {
            std::cerr << "[ERROR] Failed to open file for writing: " << chunk_file << std::endl;
            throw std::runtime_error("Failed to open file for writing");
        }
        
        out.write(data.c_str(), data.length());
        out.close();
        
        std::cout << "[INFO] Chunk " << chunk_index << " saved successfully (" 
                  << data.length() << " bytes)" << std::endl;
        return chunk_file;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to save chunk: " << e.what() << std::endl;
        throw;
    }
}

std::string readFileChunk(const std::string& file_path, long offset, long size) {
    try {
        std::cout << "[INFO] Reading chunk from: " << file_path 
                  << ", offset: " << offset << ", size: " << size << std::endl;
        
        std::ifstream file(file_path, std::ios::binary);
        if (!file) {
            std::cerr << "[ERROR] Failed to open file for reading: " << file_path << std::endl;
            throw std::runtime_error("Failed to open file for reading");
        }
        
        file.seekg(offset);
        
        std::vector<char> buffer(size);
        file.read(buffer.data(), size);
        
        long bytes_read = file.gcount();
        std::cout << "[INFO] Read " << bytes_read << " bytes" << std::endl;
        
        return std::string(buffer.data(), bytes_read);
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to read chunk: " << e.what() << std::endl;
        throw;
    }
}

bool deletePhysicalFile(const std::string& file_path) {
    try {
        std::cout << "[INFO] Deleting physical file/directory: " << file_path << std::endl;
        if (pathExists(file_path)) {
            bool result = removeDirectory(file_path);
            if (result) {
                std::cout << "[INFO] Successfully deleted: " << file_path << std::endl;
            } else {
                std::cerr << "[ERROR] Failed to delete: " << file_path << std::endl;
            }
            return result;
        }
        std::cout << "[WARN] Path does not exist: " << file_path << std::endl;
        return false;
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Delete failed: " << e.what() << std::endl;
        return false;
    }
}

json handleUploadFile(const json& request, DatabaseManager& db) {
    try {
        std::cout << "\n=== UPLOAD FILE REQUEST ===" << std::endl;
        std::cout << "Request: " << request.dump(2) << std::endl;
        
        if (!request.contains("session_id") || !request.contains("upload_mode")) {
            std::cerr << "[ERROR] Missing required fields" << std::endl;
            return {{"success", false}, {"error", "Missing required fields"}};
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        
        if (user_id.empty()) {
            std::cerr << "[ERROR] Invalid session" << std::endl;
            return {{"success", false}, {"error", "Invalid or expired session"}};
        }
        
        std::string mode = request["upload_mode"];
        std::cout << "[INFO] Upload mode: " << mode << ", User: " << user_id << std::endl;
        
        if (mode == "init") {
            // Initialize upload
            if (!request.contains("group_id") || !request.contains("folder_id") || 
                !request.contains("file_name")) {
                return {{"success", false}, {"error", "Missing required fields for init mode"}};
            }
            
            std::string group_id = request["group_id"];
            std::string folder_id = request["folder_id"];
            std::string file_name = request["file_name"];
            long file_size = request.value("file_size", 0L);
            std::string mime_type = request.value("mime_type", "application/octet-stream");
            
            std::cout << "[INFO] File: " << file_name << ", Size: " << file_size 
                      << ", Group: " << group_id << ", Folder: " << folder_id << std::endl;
            
            if (!GroupHandlers::isGroupMember(user_id, group_id, db)) {
                std::cerr << "[ERROR] User not member of group" << std::endl;
                return {{"success", false}, {"error", "You are not a member of this group"}};
            }
            
            std::string file_id = generateUUID();
            std::string file_path = "/storage/" + group_id + "/" + file_id;
            
            std::string query = "INSERT INTO files (file_id, folder_id, group_id, file_name, "
                              "file_path, file_size, mime_type, uploaded_by) VALUES ('" + 
                              file_id + "', '" + db.escapeString(folder_id) + "', '" + 
                              db.escapeString(group_id) + "', '" + 
                              db.escapeString(file_name) + "', '" + 
                              file_path + "', " + std::to_string(file_size) + ", '" + 
                              db.escapeString(mime_type) + "', '" + user_id + "')";
            
            if (!db.executeNonQuery(query)) {
                std::cerr << "[ERROR] Failed to init upload in database" << std::endl;
                return {{"success", false}, {"error", "Failed to initialize upload"}};
            }
            
            std::cout << "[INFO] Upload initialized, file_id: " << file_id << std::endl;
            return {{"success", true}, {"file_id", file_id}, {"message", "Upload initialized"}};
            
        } else if (mode == "chunk") {
            // Upload chunk
            if (!request.contains("file_id") || !request.contains("chunk_index") || 
                !request.contains("data")) {
                return {{"success", false}, {"error", "Missing required fields for chunk mode"}};
            }
            
            std::string file_id = request["file_id"];
            int chunk_index = request["chunk_index"];
            std::string data_base64 = request["data"];
            
            std::cout << "[INFO] Uploading chunk " << chunk_index << " for file " << file_id 
                      << ", base64 length: " << data_base64.length() << std::endl;
            
            // Decode base64
            std::string data;
            try {
                data = base64Decode(data_base64);
                std::cout << "[INFO] Decoded to " << data.length() << " bytes" << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "[ERROR] Base64 decode failed: " << e.what() << std::endl;
                return {{"success", false}, {"error", "Failed to decode base64 data"}};
            }
            
            std::string storage_path = "/home/anhtonton/server/storage";
            try {
                saveFileChunk(file_id, data, chunk_index, storage_path);
            } catch (const std::exception& e) {
                std::cerr << "[ERROR] Save chunk failed: " << e.what() << std::endl;
                return {{"success", false}, {"error", std::string("Failed to save chunk: ") + e.what()}};
            }
            
            return {{"success", true}, {"message", "Chunk uploaded"}, {"chunk_index", chunk_index}};
            
        } else if (mode == "complete") {
            // Complete upload
            if (!request.contains("file_id")) {
                return {{"success", false}, {"error", "Missing file_id"}};
            }
            
            std::string file_id = request["file_id"];
            std::cout << "[INFO] Completing upload for file: " << file_id << std::endl;
            
            std::string query = "UPDATE files SET updated_at = NOW() "
                              "WHERE file_id = '" + db.escapeString(file_id) + "'";
            db.executeNonQuery(query);
            
            std::cout << "[INFO] Upload completed successfully!" << std::endl;
            return {{"success", true}, {"message", "Upload completed"}, {"file_id", file_id}};
        }
        
        return {{"success", false}, {"error", "Invalid upload mode"}};
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Upload failed: " << e.what() << std::endl;
        return {{"success", false}, {"error", std::string("Upload failed: ") + e.what()}};
    }
}

json handleDownloadFile(const json& request, DatabaseManager& db) {
    try {
        std::cout << "\n=== DOWNLOAD FILE REQUEST ===" << std::endl;
        std::cout << "Request: " << request.dump(2) << std::endl;
        
        if (!request.contains("session_id") || !request.contains("file_id")) {
            return {{"success", false}, {"error", "Missing required fields"}};
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string file_id = request["file_id"];
        
        if (user_id.empty()) {
            return {{"success", false}, {"error", "Invalid or expired session"}};
        }
        
        std::cout << "[INFO] Download file: " << file_id << ", User: " << user_id << std::endl;
        
        // Get file info
        std::string query = "SELECT f.file_name, f.file_path, f.file_size, f.mime_type, f.group_id "
                          "FROM files f WHERE f.file_id = '" + db.escapeString(file_id) + "'";
        
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            std::cerr << "[ERROR] File not found" << std::endl;
            return {{"success", false}, {"error", "File not found"}};
        }
        
        std::string group_id = result[0]["group_id"].as<std::string>();
        
        if (!GroupHandlers::isGroupMember(user_id, group_id, db)) {
            std::cerr << "[ERROR] Permission denied" << std::endl;
            return {{"success", false}, {"error", "You don't have permission to download this file"}};
        }
        
        std::string download_mode = request.value("download_mode", "info");
        std::cout << "[INFO] Download mode: " << download_mode << std::endl;
        
        if (download_mode == "info") {
            // Return file info
            return {
                {"success", true},
                {"file", {
                    {"file_id", file_id},
                    {"file_name", result[0]["file_name"].as<std::string>()},
                    {"file_size", result[0]["file_size"].as<long>()},
                    {"mime_type", result[0]["mime_type"].as<std::string>()}
                }}
            };
        } else if (download_mode == "chunk") {
            // Download chunk
            long offset = request.value("offset", 0L);
            long size = request.value("size", 1048576L); // 1MB default
            
            std::cout << "[INFO] Downloading chunk - offset: " << offset << ", size: " << size << std::endl;
            
            std::string storage_path = "/home/anhtonton/server/storage";
            std::string file_path = storage_path + "/" + file_id + "/chunk_0";
            
            std::cout << "[INFO] Reading from physical path: " << file_path << std::endl;
            
            std::string data;
            try {
                data = readFileChunk(file_path, offset, size);
                std::cout << "[INFO] Successfully read " << data.length() << " bytes" << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "[ERROR] Read failed: " << e.what() << std::endl;
                return {{"success", false}, {"error", std::string("Failed to read chunk: ") + e.what()}};
            }
            
            // Encode to base64
            std::string data_base64;
            try {
                data_base64 = base64Encode(data);
                std::cout << "[INFO] Encoded to base64, length: " << data_base64.length() << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "[ERROR] Base64 encode failed" << std::endl;
                return {{"success", false}, {"error", "Failed to encode data"}};
            }
            
            return {
                {"success", true},
                {"data", data_base64},
                {"offset", offset},
                {"size", (long)data.length()}
            };
        }
        
        return {{"success", false}, {"error", "Invalid download mode"}};
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Download failed: " << e.what() << std::endl;
        return {{"success", false}, {"error", std::string("Download failed: ") + e.what()}};
    }
}

json handleListFiles(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("folder_id")) {
            return {{"success", false}, {"error", "Missing required fields"}};
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string folder_id = request["folder_id"];
        
        if (user_id.empty()) {
            return {{"success", false}, {"error", "Invalid or expired session"}};
        }
        
        // Get group_id from folder
        std::string get_group = "SELECT group_id FROM folders WHERE folder_id = '" + 
                               db.escapeString(folder_id) + "'";
        auto group_result = db.executeQuery(get_group);
        
        if (group_result.empty()) {
            return {{"success", false}, {"error", "Folder not found"}};
        }
        
        std::string group_id = group_result[0]["group_id"].as<std::string>();
        
        if (!GroupHandlers::isGroupMember(user_id, group_id, db)) {
            return {{"success", false}, {"error", "You don't have permission to access this folder"}};
        }
        
        std::string query = "SELECT file_id, file_name, file_size, mime_type, "
                          "uploaded_by, created_at, updated_at FROM files "
                          "WHERE folder_id = '" + db.escapeString(folder_id) + "' "
                          "ORDER BY created_at DESC";
        
        auto result = db.executeQuery(query);
        
        json files = json::array();
        for (const auto& row : result) {
            files.push_back({
                {"file_id", row["file_id"].as<std::string>()},
                {"file_name", row["file_name"].as<std::string>()},
                {"file_size", row["file_size"].as<long>()},
                {"mime_type", row["mime_type"].as<std::string>()},
                {"uploaded_by", row["uploaded_by"].as<std::string>()},
                {"created_at", row["created_at"].as<std::string>()},
                {"updated_at", row["updated_at"].as<std::string>()}
            });
        }
        
        return {{"success", true}, {"files", files}};
        
    } catch (const std::exception& e) {
        return {{"success", false}, {"error", std::string("Failed to list files: ") + e.what()}};
    }
}

json handleRenameFile(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("file_id") || 
            !request.contains("new_name")) {
            return {{"success", false}, {"error", "Missing required fields"}};
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string file_id = request["file_id"];
        std::string new_name = request["new_name"];
        
        if (user_id.empty()) {
            return {{"success", false}, {"error", "Invalid or expired session"}};
        }
        
        std::string query = "UPDATE files SET file_name = '" + db.escapeString(new_name) + 
                          "', updated_at = NOW() WHERE file_id = '" + 
                          db.escapeString(file_id) + "'";
        
        if (!db.executeNonQuery(query)) {
            return {{"success", false}, {"error", "Failed to rename file"}};
        }
        
        return {{"success", true}, {"message", "File renamed successfully"}};
        
    } catch (const std::exception& e) {
        return {{"success", false}, {"error", std::string("Failed to rename file: ") + e.what()}};
    }
}

json handleDeleteFile(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("file_id")) {
            return {{"success", false}, {"error", "Missing required fields"}};
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string file_id = request["file_id"];
        
        if (user_id.empty()) {
            return {{"success", false}, {"error", "Invalid or expired session"}};
        }
        
        std::cout << "[INFO] Deleting file: " << file_id << ", User: " << user_id << std::endl;
        
        // Get file path
        std::string get_path = "SELECT file_path FROM files WHERE file_id = '" + 
                             db.escapeString(file_id) + "'";
        auto result = db.executeQuery(get_path);
        
        if (!result.empty()) {
            std::string storage_path = "/home/anhtonton/server/storage";
            std::string file_path = storage_path + "/" + file_id;
            std::cout << "[INFO] Physical path to delete: " << file_path << std::endl;
            deletePhysicalFile(file_path);
        }
        
        std::string query = "DELETE FROM files WHERE file_id = '" + 
                          db.escapeString(file_id) + "'";
        
        if (!db.executeNonQuery(query)) {
            return {{"success", false}, {"error", "Failed to delete file"}};
        }
        
        return {{"success", true}, {"message", "File deleted successfully"}};
        
    } catch (const std::exception& e) {
        return {{"success", false}, {"error", std::string("Failed to delete file: ") + e.what()}};
    }
}

json handleCopyFile(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("file_id") || 
            !request.contains("target_folder_id")) {
            return {{"success", false}, {"error", "Missing required fields"}};
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string file_id = request["file_id"];
        std::string target_folder_id = request["target_folder_id"];
        
        if (user_id.empty()) {
            return {{"success", false}, {"error", "Invalid or expired session"}};
        }
        
        // Get original file info
        std::string get_file = "SELECT * FROM files WHERE file_id = '" + 
                             db.escapeString(file_id) + "'";
        auto result = db.executeQuery(get_file);
        
        if (result.empty()) {
            return {{"success", false}, {"error", "File not found"}};
        }
        
        std::string new_file_id = generateUUID();
        std::string file_name = result[0]["file_name"].as<std::string>();
        std::string group_id = result[0]["group_id"].as<std::string>();
        long file_size = result[0]["file_size"].as<long>();
        std::string mime_type = result[0]["mime_type"].as<std::string>();
        
        std::string new_path = "/storage/" + group_id + "/" + new_file_id;
        
        std::string query = "INSERT INTO files (file_id, folder_id, group_id, file_name, "
                          "file_path, file_size, mime_type, uploaded_by) VALUES ('" + 
                          new_file_id + "', '" + db.escapeString(target_folder_id) + "', '" + 
                          group_id + "', '" + db.escapeString(file_name) + "', '" + 
                          new_path + "', " + std::to_string(file_size) + ", '" + 
                          db.escapeString(mime_type) + "', '" + user_id + "')";
        
        if (!db.executeNonQuery(query)) {
            return {{"success", false}, {"error", "Failed to copy file"}};
        }
        
        std::cout << "[INFO] Copying physical file from " << file_id << " to " << new_file_id << std::endl;
        
        // Copy physical file
        std::string storage_path = "/home/anhtonton/server/storage";
        std::string src = storage_path + "/" + file_id;
        std::string dst = storage_path + "/" + new_file_id;
        
        try {
            copyDirectoryRecursive(src, dst);
            std::cout << "[INFO] Physical copy completed" << std::endl;
        } catch (...) {
            std::cerr << "[WARN] Physical copy failed but database record exists" << std::endl;
        }
        
        return {{"success", true}, {"message", "File copied successfully"}, {"new_file_id", new_file_id}};
        
    } catch (const std::exception& e) {
        return {{"success", false}, {"error", std::string("Failed to copy file: ") + e.what()}};
    }
}

json handleMoveFile(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("file_id") || 
            !request.contains("target_folder_id")) {
            return {{"success", false}, {"error", "Missing required fields"}};
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string file_id = request["file_id"];
        std::string target_folder_id = request["target_folder_id"];
        
        if (user_id.empty()) {
            return {{"success", false}, {"error", "Invalid or expired session"}};
        }
        
        std::string query = "UPDATE files SET folder_id = '" + 
                          db.escapeString(target_folder_id) + 
                          "', updated_at = NOW() WHERE file_id = '" + 
                          db.escapeString(file_id) + "'";
        
        if (!db.executeNonQuery(query)) {
            return {{"success", false}, {"error", "Failed to move file"}};
        }
        
        return {{"success", true}, {"message", "File moved successfully"}};
        
    } catch (const std::exception& e) {
        return {{"success", false}, {"error", std::string("Failed to move file: ") + e.what()}};
    }
}

} // namespace FileHandlers
