#!/bin/bash

# Test script for File Share Server

SERVER="localhost"
PORT="8080"

echo "=== Testing File Share Server ==="
echo ""

# 1. Register
echo "1. Registering user..."
REGISTER_RESPONSE=$(echo '{"action":"register","username":"testuser","email":"test@test.com","password":"123456"}' | nc $SERVER $PORT)
echo "Response: $REGISTER_RESPONSE"
echo ""

# 2. Login
echo "2. Logging in..."
LOGIN_RESPONSE=$(echo '{"action":"login","username":"testuser","password":"123456"}' | nc $SERVER $PORT)
echo "Response: $LOGIN_RESPONSE"
SESSION_ID=$(echo $LOGIN_RESPONSE | grep -oP '"session_id":"[^"]*"' | cut -d'"' -f4)
echo "Session ID: $SESSION_ID"
echo ""

# 3. Create Group
echo "3. Creating group..."
GROUP_RESPONSE=$(echo "{\"action\":\"create_group\",\"session_id\":\"$SESSION_ID\",\"group_name\":\"Test Group\"}" | nc $SERVER $PORT)
echo "Response: $GROUP_RESPONSE"
GROUP_ID=$(echo $GROUP_RESPONSE | grep -oP '"group_id":"[^"]*"' | cut -d'"' -f4)
echo "Group ID: $GROUP_ID"
echo ""

# 4. Create Folder
echo "4. Creating folder..."
FOLDER_RESPONSE=$(echo "{\"action\":\"create_folder\",\"session_id\":\"$SESSION_ID\",\"group_id\":\"$GROUP_ID\",\"folder_name\":\"Test Folder\"}" | nc $SERVER $PORT)
echo "Response: $FOLDER_RESPONSE"
FOLDER_ID=$(echo $FOLDER_RESPONSE | grep -oP '"folder_id":"[^"]*"' | cut -d'"' -f4)
echo "Folder ID: $FOLDER_ID"
echo ""

# 5. List Groups
echo "5. Listing groups..."
LIST_RESPONSE=$(echo "{\"action\":\"list_groups\",\"session_id\":\"$SESSION_ID\"}" | nc $SERVER $PORT)
echo "Response: $LIST_RESPONSE"
echo ""

echo "=== Test completed ==="
echo "Save these IDs for further testing:"
echo "  SESSION_ID: $SESSION_ID"
echo "  GROUP_ID: $GROUP_ID"
echo "  FOLDER_ID: $FOLDER_ID"
