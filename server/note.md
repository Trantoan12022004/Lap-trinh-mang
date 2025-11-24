# Chuyển sang user postgres
sudo -i -u postgres

# Vào PostgreSQL shell
psql

# Kết nối với database
psql -U anhtonton -d fileshare -h localhost

# Hoặc với user postgres
sudo -u postgres psql fileshare

-- Tạo database mới
CREATE DATABASE fileshare;

-- Tạo user mới
CREATE USER ten_user WITH PASSWORD 'mat_khau';

-- Phân quyền cho user
GRANT ALL PRIVILEGES ON DATABASE fileshare TO ten_user;

-- Thoát
\q


-- Liệt kê databases
\l

-- Liệt kê users
\du

-- Kết nối database khác
\c fileshare

-- Liệt kê tables
\dt

-- Thoát
\q


# Cài đặt các thư viện cần thiết
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    libpq-dev \
    libpqxx-dev \
    nlohmann-json3-dev \
    libssl-dev \
    uuid-dev

# Kiểm tra PostgreSQL đã cài
sudo systemctl status postgresql