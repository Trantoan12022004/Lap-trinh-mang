#!/bin/bash

echo "=== Setting up File Share Server Database ==="

# Database credentials
DB_NAME="fileshare"
DB_USER="anhtonton"
DB_PASSWORD="120204"

# Check if PostgreSQL is running
if ! systemctl is-active --quiet postgresql; then
    echo "Starting PostgreSQL..."
    sudo systemctl start postgresql
fi

# Create database and user
echo "Creating database and user..."
sudo -u postgres psql << EOF
-- Drop database if exists (for clean setup)
DROP DATABASE IF EXISTS $DB_NAME;
DROP USER IF EXISTS $DB_USER;

-- Create user and database
CREATE USER $DB_USER WITH PASSWORD '$DB_PASSWORD';
CREATE DATABASE $DB_NAME OWNER $DB_USER;

-- Grant privileges
GRANT ALL PRIVILEGES ON DATABASE $DB_NAME TO $DB_USER;
EOF

if [ $? -ne 0 ]; then
    echo "Failed to create database!"
    exit 1
fi

# Import schema
echo "Importing database schema..."
PGPASSWORD=$DB_PASSWORD psql -U $DB_USER -d $DB_NAME -h localhost -f database.sql

if [ $? -ne 0 ]; then
    echo "Failed to import schema!"
    exit 1
fi

echo "=== Database setup complete! ==="
