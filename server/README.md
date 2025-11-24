# File Share Server

Server chia sẻ file với đầy đủ chức năng quản lý người dùng, nhóm, và file/folder.

## Yêu cầu hệ thống

- Ubuntu/Debian Linux
- PostgreSQL 12+
- C++17 compiler (g++ 7+)
- CMake 3.10+

## Cài đặt dependencies

```bash
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    libpq-dev \
    libpqxx-dev \
    nlohmann-json3-dev \
    libssl-dev \
    uuid-dev \
    postgresql \
    postgresql-contrib
```

## Cấu hình Database

1. Khởi động PostgreSQL:
```bash
sudo systemctl start postgresql
sudo systemctl enable postgresql
```

2. Tạo database và import schema:
```bash
sudo -u postgres psql -c "CREATE DATABASE fileshare;"
sudo -u postgres psql -c "CREATE USER anhtonton WITH PASSWORD '120204';"
sudo -u postgres psql -c "GRANT ALL PRIVILEGES ON DATABASE fileshare TO anhtonton;"
psql -U anhtonton -d fileshare -h localhost < database.sql
```

## Build Server

```bash
mkdir build
cd build
cmake ..
make
```

## Chạy Server

```bash
cd build
./FileShareServer ../config.json
```

Server sẽ lắng nghe trên port 8080.

## API Request Format

Tất cả request/response đều là JSON format.

### Đăng ký
```json
{
  "action": "register",
  "username": "user1",
  "email": "user1@example.com",
  "password": "password123"
}
```

### Đăng nhập
```json
{
  "action": "login",
  "username": "user1",
  "password": "password123"
}
```

Response:
```json
{
  "success": true,
  "message": "Login successful",
  "session_id": "uuid-here",
  "user_id": "uuid-here",
  "role": "USER"
}
```

### Tạo nhóm
```json
{
  "action": "create_group",
  "session_id": "your-session-id",
  "group_name": "My Group"
}
```

### Upload file (3 bước)

**Bước 1: Initialize upload**
```json
{
  "action": "upload_file",
  "session_id": "your-session-id",
  "group_id": "group-uuid",
  "folder_id": "folder-uuid",
  "file_name": "document.pdf",
  "upload_mode": "init",
  "file_size": 1024000,
  "mime_type": "application/pdf"
}
```

**Bước 2: Upload chunks**
```json
{
  "action": "upload_file",
  "session_id": "your-session-id",
  "upload_mode": "chunk",
  "file_id": "file-uuid",
  "chunk_index": 0,
  "data": "base64-encoded-data"
}
```

**Bước 3: Complete upload**
```json
{
  "action": "upload_file",
  "session_id": "your-session-id",
  "upload_mode": "complete",
  "file_id": "file-uuid"
}
```

### Download file

**Get file info:**
```json
{
  "action": "download_file",
  "session_id": "your-session-id",
  "file_id": "file-uuid",
  "download_mode": "info"
}
```

**Download chunk:**
```json
{
  "action": "download_file",
  "session_id": "your-session-id",
  "file_id": "file-uuid",
  "download_mode": "chunk",
  "offset": 0,
  "size": 1048576
}
```

### Liệt kê nội dung thư mục
```json
{
  "action": "list_folder_content",
  "session_id": "your-session-id",
  "folder_id": "folder-uuid"
}
```

## Danh sách đầy đủ các Action

### Authentication
- `register` - Đăng ký tài khoản
- `login` - Đăng nhập
- `logout` - Đăng xuất
- `verify_session` - Xác thực session
- `get_user_info` - Lấy thông tin user
- `update_user` - Cập nhật thông tin user

### Group Management
- `create_group` - Tạo nhóm
- `list_groups` - Liệt kê nhóm
- `get_group_info` - Lấy thông tin nhóm
- `list_group_members` - Liệt kê thành viên
- `request_join_group` - Yêu cầu tham gia nhóm
- `approve_join_request` - Phê duyệt yêu cầu
- `reject_join_request` - Từ chối yêu cầu
- `invite_to_group` - Mời vào nhóm
- `accept_invite` - Chấp nhận lời mời
- `reject_invite` - Từ chối lời mời
- `leave_group` - Rời nhóm
- `remove_member` - Xóa thành viên

### File Operations
- `upload_file` - Upload file
- `download_file` - Download file
- `list_files` - Liệt kê file
- `rename_file` - Đổi tên file
- `delete_file` - Xóa file
- `copy_file` - Copy file
- `move_file` - Di chuyển file

### Folder Operations
- `create_folder` - Tạo thư mục
- `list_folder_content` - Liệt kê nội dung
- `rename_folder` - Đổi tên thư mục
- `delete_folder` - Xóa thư mục
- `copy_folder` - Copy thư mục
- `move_folder` - Di chuyển thư mục

## Test với netcat

```bash
# Kết nối tới server
nc localhost 8080

# Gửi request (paste JSON và Enter)
{"action":"register","username":"test","email":"test@test.com","password":"123456"}
```

## Cấu trúc Project

```
server/
├── CMakeLists.txt
├── config.json
├── database.sql
├── README.md
├── include/
│   ├── AuthHandlers.h
│   ├── DatabaseManager.h
│   ├── FileHandlers.h
│   ├── FolderHandlers.h
│   ├── GroupHandlers.h
│   ├── Logger.h
│   └── SocketServer.h
├── src/
│   ├── AuthHandlers.cpp
│   ├── DatabaseManager.cpp
│   ├── FileHandlers.cpp
│   ├── FolderHandlers.cpp
│   ├── GroupHandlers.cpp
│   ├── Logger.cpp
│   ├── SocketServer.cpp
│   └── main.cpp
└── storage/
```

## Lưu ý

- Server hỗ trợ upload/download file kích thước lớn qua chunk mechanism
- Session timeout: 60 phút (có thể cấu hình trong config.json)
- Tất cả password được hash bằng SHA256
- Log tự động ghi vào database
- Multi-threaded: mỗi client connection chạy trên thread riêng

## Troubleshooting

**Lỗi kết nối database:**
- Kiểm tra PostgreSQL đang chạy: `sudo systemctl status postgresql`
- Kiểm tra thông tin kết nối trong `config.json`

**Lỗi compile:**
- Đảm bảo đã cài đủ dependencies
- Kiểm tra version C++ compiler hỗ trợ C++17

**Port đã được sử dụng:**
- Thay đổi port trong `config.json`
- Hoặc kill process đang dùng port: `sudo lsof -ti:8080 | xargs kill -9`
