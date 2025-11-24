#include "GroupHandlers.h"
#include "AuthHandlers.h"

namespace GroupHandlers {

bool isGroupOwner(const std::string& user_id, const std::string& group_id, DatabaseManager& db) {
    try {
        std::string query = "SELECT owner_id FROM groups WHERE group_id = '" + 
                          db.escapeString(group_id) + "'";
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return false;
        }
        
        return result[0]["owner_id"].as<std::string>() == user_id;
    } catch (const std::exception& e) {
        return false;
    }
}

bool isGroupMember(const std::string& user_id, const std::string& group_id, DatabaseManager& db) {
    try {
        std::string query = "SELECT 1 FROM group_members WHERE group_id = '" + 
                          db.escapeString(group_id) + "' AND user_id = '" + 
                          db.escapeString(user_id) + "'";
        auto result = db.executeQuery(query);
        
        return !result.empty();
    } catch (const std::exception& e) {
        return false;
    }
}

json handleCreateGroup(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("group_name")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, group_name"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        std::string group_name = request["group_name"];
        
        // Tạo nhóm
        std::string query = "INSERT INTO groups (group_name, owner_id) VALUES ('" + 
                          db.escapeString(group_name) + "', '" + 
                          user_id + "') RETURNING group_id";
        
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Failed to create group"}
            };
        }
        
        std::string group_id = result[0]["group_id"].as<std::string>();
        
        // Thêm owner vào group_members
        std::string add_member = "INSERT INTO group_members (group_id, user_id, role) VALUES ('" + 
                               group_id + "', '" + user_id + "', 'OWNER')";
        db.executeNonQuery(add_member);
        
        // Tạo thư mục root cho nhóm
        std::string create_root = "INSERT INTO folders (group_id, parent_id, folder_name, created_by) "
                                "VALUES ('" + group_id + "', NULL, 'root', '" + user_id + "')";
        db.executeNonQuery(create_root);
        
        return {
            {"success", true},
            {"message", "Group created successfully"},
            {"group_id", group_id}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to create group: ") + e.what()}
        };
    }
}

json handleListGroups(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id")) {
            return {
                {"success", false},
                {"error", "Missing session_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        std::string query = "SELECT g.group_id, g.group_name, g.owner_id, g.created_at, "
                          "gm.role FROM groups g "
                          "JOIN group_members gm ON g.group_id = gm.group_id "
                          "WHERE gm.user_id = '" + db.escapeString(user_id) + "' "
                          "ORDER BY g.created_at DESC";
        
        auto result = db.executeQuery(query);
        
        json groups = json::array();
        for (const auto& row : result) {
            groups.push_back({
                {"group_id", row["group_id"].as<std::string>()},
                {"group_name", row["group_name"].as<std::string>()},
                {"owner_id", row["owner_id"].as<std::string>()},
                {"role", row["role"].as<std::string>()},
                {"created_at", row["created_at"].as<std::string>()}
            });
        }
        
        return {
            {"success", true},
            {"groups", groups}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to list groups: ") + e.what()}
        };
    }
}

json handleGetGroupInfo(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("group_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, group_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string group_id = request["group_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        if (!isGroupMember(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "You are not a member of this group"}
            };
        }
        
        std::string query = "SELECT group_id, group_name, owner_id, created_at FROM groups "
                          "WHERE group_id = '" + db.escapeString(group_id) + "'";
        
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Group not found"}
            };
        }
        
        return {
            {"success", true},
            {"group", {
                {"group_id", result[0]["group_id"].as<std::string>()},
                {"group_name", result[0]["group_name"].as<std::string>()},
                {"owner_id", result[0]["owner_id"].as<std::string>()},
                {"created_at", result[0]["created_at"].as<std::string>()}
            }}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to get group info: ") + e.what()}
        };
    }
}

json handleListGroupMembers(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("group_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, group_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string group_id = request["group_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        if (!isGroupMember(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "You are not a member of this group"}
            };
        }
        
        std::string query = "SELECT u.user_id, u.username, u.email, gm.role, gm.joined_at "
                          "FROM group_members gm "
                          "JOIN users u ON gm.user_id = u.user_id "
                          "WHERE gm.group_id = '" + db.escapeString(group_id) + "' "
                          "ORDER BY gm.joined_at";
        
        auto result = db.executeQuery(query);
        
        json members = json::array();
        for (const auto& row : result) {
            members.push_back({
                {"user_id", row["user_id"].as<std::string>()},
                {"username", row["username"].as<std::string>()},
                {"email", row["email"].as<std::string>()},
                {"role", row["role"].as<std::string>()},
                {"joined_at", row["joined_at"].as<std::string>()}
            });
        }
        
        return {
            {"success", true},
            {"members", members}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to list members: ") + e.what()}
        };
    }
}

json handleRequestJoinGroup(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("group_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, group_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string group_id = request["group_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        if (isGroupMember(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "You are already a member of this group"}
            };
        }
        
        // Kiểm tra đã có request pending chưa
        std::string check = "SELECT 1 FROM group_join_requests WHERE group_id = '" + 
                          db.escapeString(group_id) + "' AND user_id = '" + 
                          user_id + "' AND status = 'PENDING'";
        auto existing = db.executeQuery(check);
        
        if (!existing.empty()) {
            return {
                {"success", false},
                {"error", "You already have a pending request"}
            };
        }
        
        std::string query = "INSERT INTO group_join_requests (group_id, user_id, status) "
                          "VALUES ('" + db.escapeString(group_id) + "', '" + 
                          user_id + "', 'PENDING') RETURNING request_id";
        
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Failed to create join request"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Join request sent successfully"},
            {"request_id", result[0]["request_id"].as<std::string>()}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to request join: ") + e.what()}
        };
    }
}

json handleApproveJoinRequest(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("request_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, request_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string request_id = request["request_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        // Lấy thông tin request
        std::string query = "SELECT group_id, user_id FROM group_join_requests "
                          "WHERE request_id = '" + db.escapeString(request_id) + "' "
                          "AND status = 'PENDING'";
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Request not found or already processed"}
            };
        }
        
        std::string group_id = result[0]["group_id"].as<std::string>();
        std::string requester_id = result[0]["user_id"].as<std::string>();
        
        // Kiểm tra quyền (phải là owner)
        if (!isGroupOwner(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "Only group owner can approve requests"}
            };
        }
        
        // Thêm user vào nhóm
        std::string add_member = "INSERT INTO group_members (group_id, user_id, role) "
                               "VALUES ('" + group_id + "', '" + requester_id + "', 'MEMBER')";
        
        if (!db.executeNonQuery(add_member)) {
            return {
                {"success", false},
                {"error", "Failed to add member to group"}
            };
        }
        
        // Cập nhật status
        std::string update = "UPDATE group_join_requests SET status = 'APPROVED', "
                           "responded_at = NOW() WHERE request_id = '" + 
                           db.escapeString(request_id) + "'";
        db.executeNonQuery(update);
        
        return {
            {"success", true},
            {"message", "Join request approved"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to approve request: ") + e.what()}
        };
    }
}

json handleRejectJoinRequest(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("request_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, request_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string request_id = request["request_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        // Lấy thông tin request
        std::string query = "SELECT group_id FROM group_join_requests "
                          "WHERE request_id = '" + db.escapeString(request_id) + "' "
                          "AND status = 'PENDING'";
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Request not found or already processed"}
            };
        }
        
        std::string group_id = result[0]["group_id"].as<std::string>();
        
        if (!isGroupOwner(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "Only group owner can reject requests"}
            };
        }
        
        std::string update = "UPDATE group_join_requests SET status = 'REJECTED', "
                           "responded_at = NOW() WHERE request_id = '" + 
                           db.escapeString(request_id) + "'";
        db.executeNonQuery(update);
        
        return {
            {"success", true},
            {"message", "Join request rejected"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to reject request: ") + e.what()}
        };
    }
}

json handleInviteToGroup(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("group_id") || 
            !request.contains("invitee_email")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, group_id, invitee_email"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string group_id = request["group_id"];
        std::string invitee_email = request["invitee_email"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        if (!isGroupOwner(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "Only group owner can invite members"}
            };
        }
        
        std::string query = "INSERT INTO group_invites (group_id, inviter_id, invitee_email, status) "
                          "VALUES ('" + db.escapeString(group_id) + "', '" + 
                          user_id + "', '" + db.escapeString(invitee_email) + "', 'PENDING') "
                          "RETURNING invite_id";
        
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Failed to create invite"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Invite sent successfully"},
            {"invite_id", result[0]["invite_id"].as<std::string>()}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to invite: ") + e.what()}
        };
    }
}

json handleAcceptInvite(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("invite_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, invite_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string invite_id = request["invite_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        // Lấy email của user
        std::string get_email = "SELECT email FROM users WHERE user_id = '" + user_id + "'";
        auto email_result = db.executeQuery(get_email);
        
        if (email_result.empty()) {
            return {
                {"success", false},
                {"error", "User not found"}
            };
        }
        
        std::string user_email = email_result[0]["email"].as<std::string>();
        
        // Lấy thông tin invite
        std::string query = "SELECT group_id, invitee_email FROM group_invites "
                          "WHERE invite_id = '" + db.escapeString(invite_id) + "' "
                          "AND status = 'PENDING'";
        auto result = db.executeQuery(query);
        
        if (result.empty()) {
            return {
                {"success", false},
                {"error", "Invite not found or already processed"}
            };
        }
        
        std::string group_id = result[0]["group_id"].as<std::string>();
        std::string invitee_email = result[0]["invitee_email"].as<std::string>();
        
        if (user_email != invitee_email) {
            return {
                {"success", false},
                {"error", "This invite is not for you"}
            };
        }
        
        // Thêm user vào nhóm
        std::string add_member = "INSERT INTO group_members (group_id, user_id, role) "
                               "VALUES ('" + group_id + "', '" + user_id + "', 'MEMBER')";
        
        if (!db.executeNonQuery(add_member)) {
            return {
                {"success", false},
                {"error", "Failed to add member to group"}
            };
        }
        
        // Cập nhật status
        std::string update = "UPDATE group_invites SET status = 'ACCEPTED', "
                           "responded_at = NOW() WHERE invite_id = '" + 
                           db.escapeString(invite_id) + "'";
        db.executeNonQuery(update);
        
        return {
            {"success", true},
            {"message", "Invite accepted successfully"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to accept invite: ") + e.what()}
        };
    }
}

json handleRejectInvite(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("invite_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, invite_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string invite_id = request["invite_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        std::string update = "UPDATE group_invites SET status = 'REJECTED', "
                           "responded_at = NOW() WHERE invite_id = '" + 
                           db.escapeString(invite_id) + "' AND status = 'PENDING'";
        
        if (!db.executeNonQuery(update)) {
            return {
                {"success", false},
                {"error", "Failed to reject invite"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Invite rejected"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to reject invite: ") + e.what()}
        };
    }
}

json handleLeaveGroup(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("group_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, group_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string group_id = request["group_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        if (isGroupOwner(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "Owner cannot leave group. Transfer ownership or delete the group"}
            };
        }
        
        std::string query = "DELETE FROM group_members WHERE group_id = '" + 
                          db.escapeString(group_id) + "' AND user_id = '" + user_id + "'";
        
        if (!db.executeNonQuery(query)) {
            return {
                {"success", false},
                {"error", "Failed to leave group"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Left group successfully"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to leave group: ") + e.what()}
        };
    }
}

json handleRemoveMember(const json& request, DatabaseManager& db) {
    try {
        if (!request.contains("session_id") || !request.contains("group_id") || 
            !request.contains("member_id")) {
            return {
                {"success", false},
                {"error", "Missing required fields: session_id, group_id, member_id"}
            };
        }
        
        std::string session_id = request["session_id"];
        std::string user_id = AuthHandlers::getUserIdFromSession(session_id, db);
        std::string group_id = request["group_id"];
        std::string member_id = request["member_id"];
        
        if (user_id.empty()) {
            return {
                {"success", false},
                {"error", "Invalid or expired session"}
            };
        }
        
        if (!isGroupOwner(user_id, group_id, db)) {
            return {
                {"success", false},
                {"error", "Only group owner can remove members"}
            };
        }
        
        if (member_id == user_id) {
            return {
                {"success", false},
                {"error", "Cannot remove yourself. Use leave group instead"}
            };
        }
        
        std::string query = "DELETE FROM group_members WHERE group_id = '" + 
                          db.escapeString(group_id) + "' AND user_id = '" + 
                          db.escapeString(member_id) + "'";
        
        if (!db.executeNonQuery(query)) {
            return {
                {"success", false},
                {"error", "Failed to remove member"}
            };
        }
        
        return {
            {"success", true},
            {"message", "Member removed successfully"}
        };
        
    } catch (const std::exception& e) {
        return {
            {"success", false},
            {"error", std::string("Failed to remove member: ") + e.what()}
        };
    }
}

} // namespace GroupHandlers
