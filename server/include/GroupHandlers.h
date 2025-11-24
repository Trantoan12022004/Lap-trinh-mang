#ifndef GROUP_HANDLERS_H
#define GROUP_HANDLERS_H

#include <nlohmann/json.hpp>
#include "DatabaseManager.h"

using json = nlohmann::json;

namespace GroupHandlers {
    // Tạo nhóm
    json handleCreateGroup(const json& request, DatabaseManager& db);
    
    // Liệt kê nhóm của user
    json handleListGroups(const json& request, DatabaseManager& db);
    
    // Lấy thông tin nhóm
    json handleGetGroupInfo(const json& request, DatabaseManager& db);
    
    // Liệt kê thành viên trong nhóm
    json handleListGroupMembers(const json& request, DatabaseManager& db);
    
    // Yêu cầu tham gia nhóm
    json handleRequestJoinGroup(const json& request, DatabaseManager& db);
    
    // Phê duyệt yêu cầu tham gia
    json handleApproveJoinRequest(const json& request, DatabaseManager& db);
    
    // Từ chối yêu cầu tham gia
    json handleRejectJoinRequest(const json& request, DatabaseManager& db);
    
    // Mời user vào nhóm
    json handleInviteToGroup(const json& request, DatabaseManager& db);
    
    // Chấp nhận lời mời
    json handleAcceptInvite(const json& request, DatabaseManager& db);
    
    // Từ chối lời mời
    json handleRejectInvite(const json& request, DatabaseManager& db);
    
    // Rời nhóm
    json handleLeaveGroup(const json& request, DatabaseManager& db);
    
    // Xóa thành viên khỏi nhóm
    json handleRemoveMember(const json& request, DatabaseManager& db);
    
    // Helper functions
    bool isGroupOwner(const std::string& user_id, const std::string& group_id, DatabaseManager& db);
    bool isGroupMember(const std::string& user_id, const std::string& group_id, DatabaseManager& db);
}

#endif // GROUP_HANDLERS_H
