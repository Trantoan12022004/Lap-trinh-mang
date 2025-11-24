#ifndef FOLDER_HANDLERS_H
#define FOLDER_HANDLERS_H

#include <nlohmann/json.hpp>
#include "DatabaseManager.h"

using json = nlohmann::json;

namespace FolderHandlers {
    // Tạo thư mục
    json handleCreateFolder(const json& request, DatabaseManager& db);
    
    // Liệt kê nội dung thư mục
    json handleListFolderContent(const json& request, DatabaseManager& db);
    
    // Đổi tên thư mục
    json handleRenameFolder(const json& request, DatabaseManager& db);
    
    // Xóa thư mục
    json handleDeleteFolder(const json& request, DatabaseManager& db);
    
    // Copy thư mục
    json handleCopyFolder(const json& request, DatabaseManager& db);
    
    // Di chuyển thư mục
    json handleMoveFolder(const json& request, DatabaseManager& db);
}

#endif // FOLDER_HANDLERS_H
