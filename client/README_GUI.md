# File Share Client GUI

Ứng dụng GUI Windows cho File Share Client với giao diện đồ họa thân thiện.

## Tính năng

### Giao diện chính

-   **Connection Panel**: Kết nối đến server (IP + Port)
-   **User Panel**: Đăng nhập/Đăng ký tài khoản
-   **Action Buttons**: Các nút chức năng chính
-   **ListView**: Hiển thị danh sách Groups/Folders/Files
-   **Status Bar**: Hiển thị trạng thái thao tác

### Chức năng

1. **Quản lý kết nối**

    - Nhập IP server và port
    - Kết nối/ngắt kết nối

2. **Quản lý người dùng**

    - Đăng ký tài khoản
    - Đăng nhập
    - Đăng xuất

3. **Quản lý Group**

    - Tạo group mới
    - Liệt kê các group
    - Double-click vào group để xem nội dung

4. **Quản lý Folder**

    - Tạo folder trong group
    - Duyệt qua các folder
    - Xóa folder

5. **Quản lý File**
    - Upload file (với progress bar)
    - Download file (với progress bar)
    - Xóa file
    - Hiển thị kích thước file

## Build và chạy

### Compile:

```bash
make -f MakefileGUI
```

Hoặc:

```bash
g++ -std=c++17 -I. -mwindows -o FileShareClientGUI.exe FileShareClientGUI.cpp -lws2_32 -lcomctl32 -lcomdlg32 -lole32 -luuid
```

### Chạy:

```bash
.\FileShareClientGUI.exe
```

## Hướng dẫn sử dụng

1. **Kết nối server**

    - Nhập IP server (mặc định: 192.168.56.101)
    - Nhập port (mặc định: 8080)
    - Click "Connect"

2. **Đăng nhập**

    - Nhập username và password
    - Click "Login"
    - Hoặc "Register" nếu chưa có tài khoản

3. **Duyệt nội dung**

    - Click "List Groups" để xem danh sách nhóm
    - Double-click vào group để xem folders/files
    - Double-click vào folder để vào trong folder đó

4. **Upload file**

    - Chọn group/folder đích
    - Click "Upload File"
    - Chọn file từ dialog
    - Đợi upload hoàn tất

5. **Download file**

    - Chọn file trong ListView
    - Click "Download"
    - Chọn vị trí lưu
    - Đợi download hoàn tất

6. **Xóa item**
    - Chọn file/folder trong ListView
    - Click "Delete"
    - Xác nhận xóa

## Giao diện

```
╔════════════════════════════════════════════════════════════╗
║  Server: [192.168.56.101] Port: [8080]  [Connect]         ║
║  Username: [______] Password: [******] [Login] [Register] ║
╠════════════════════════════════════════════════════════════╣
║ [Create Group] [List Groups] [Create Folder] [Upload]     ║
║ [Download] [Refresh] [Delete]                              ║
╠════════════════════════════════════════════════════════════╣
║  Name          | Type   | ID            | Size            ║
║  My Group      | Group  | uuid-123...   |                 ║
║  Documents     | Folder | uuid-456...   |                 ║
║  report.pdf    | File   | uuid-789...   | 1024 bytes      ║
║                                                            ║
╠════════════════════════════════════════════════════════════╣
║  Status: Ready                                             ║
╚════════════════════════════════════════════════════════════╝
```

## Yêu cầu hệ thống

-   Windows 7 trở lên
-   Visual C++ Redistributable
-   Kết nối mạng đến server

## Lưu ý

-   Upload/Download file lớn sẽ hiển thị progress
-   Double-click để navigate vào folders
-   Phải đăng nhập trước khi thực hiện các thao tác
-   Server phải đang chạy trước khi connect
