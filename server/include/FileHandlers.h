#ifndef FILE_HANDLERS_H
#define FILE_HANDLERS_H

#include <nlohmann/json.hpp>
#include "DatabaseManager.h"

using json = nlohmann::json;

namespace FileHandlers {
    // Upload file
    json handleUploadFile(const json& request, DatabaseManager& db);
    
    // Download file
    json handleDownloadFile(const json& request, DatabaseManager& db);
    
    // Liệt kê file trong thư mục
    json handleListFiles(const json& request, DatabaseManager& db);
    
    // Đổi tên file
    json handleRenameFile(const json& request, DatabaseManager& db);
    
    // Xóa file
    json handleDeleteFile(const json& request, DatabaseManager& db);
    
    // Copy file
    json handleCopyFile(const json& request, DatabaseManager& db);
    
    // Di chuyển file
    json handleMoveFile(const json& request, DatabaseManager& db);
    
    // Helper functions
    std::string saveFileChunk(const std::string& file_id, const std::string& data, 
                             int chunk_index, const std::string& storage_path);
    std::string readFileChunk(const std::string& file_path, long offset, long size);
    bool deletePhysicalFile(const std::string& file_path);
}

#endif // FILE_HANDLERS_H
