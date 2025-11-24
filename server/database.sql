-- 🏗 1. BẢNG USERS
CREATE TABLE users (
    user_id         UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    username        VARCHAR(50) UNIQUE NOT NULL,
    email           VARCHAR(100) UNIQUE NOT NULL,
    password_hash   VARCHAR(255) NOT NULL,
    role            VARCHAR(20) DEFAULT 'USER',
    created_at      TIMESTAMP DEFAULT NOW(),
    updated_at      TIMESTAMP DEFAULT NOW()
);

-- 🏗 2. BẢNG SESSIONS
CREATE TABLE sessions (
    session_id      UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    user_id         UUID REFERENCES users(user_id) ON DELETE CASCADE,
    refresh_token   TEXT NOT NULL,
    user_agent      TEXT,
    ip_address      TEXT,
    expires_at      TIMESTAMP,
    created_at      TIMESTAMP DEFAULT NOW()
);

-- 🏗 3. BẢNG GROUPS
CREATE TABLE groups (
    group_id        UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    group_name      VARCHAR(100) NOT NULL,
    owner_id        UUID REFERENCES users(user_id),
    created_at      TIMESTAMP DEFAULT NOW()
);

-- 🏗 4. BẢNG GROUP_MEMBERS
CREATE TABLE group_members (
    group_id    UUID REFERENCES groups(group_id) ON DELETE CASCADE,
    user_id     UUID REFERENCES users(user_id) ON DELETE CASCADE,
    role        VARCHAR(20) DEFAULT 'MEMBER',
    joined_at   TIMESTAMP DEFAULT NOW(),
    PRIMARY KEY (group_id, user_id)
);

-- 🏗 5. BẢNG GROUP_INVITES
CREATE TABLE group_invites (
    invite_id     UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    group_id      UUID REFERENCES groups(group_id) ON DELETE CASCADE,
    inviter_id    UUID REFERENCES users(user_id),
    invitee_email TEXT NOT NULL,
    status        VARCHAR(20) DEFAULT 'PENDING',
    created_at    TIMESTAMP DEFAULT NOW(),
    responded_at  TIMESTAMP
);

-- 🏗 6. BẢNG GROUP_JOIN_REQUESTS
CREATE TABLE group_join_requests (
    request_id      UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    group_id        UUID REFERENCES groups(group_id) ON DELETE CASCADE,
    user_id         UUID REFERENCES users(user_id),
    status          VARCHAR(20) DEFAULT 'PENDING',
    created_at      TIMESTAMP DEFAULT NOW(),
    responded_at    TIMESTAMP
);

-- 🏗 7. BẢNG FOLDERS
CREATE TABLE folders (
    folder_id       UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    group_id        UUID REFERENCES groups(group_id) ON DELETE CASCADE,
    parent_id       UUID REFERENCES folders(folder_id),
    folder_name     VARCHAR(255) NOT NULL,
    created_by      UUID REFERENCES users(user_id),
    created_at      TIMESTAMP DEFAULT NOW()
);

-- 🏗 8. BẢNG FILES
CREATE TABLE files (
    file_id         UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    folder_id       UUID REFERENCES folders(folder_id) ON DELETE CASCADE,
    group_id        UUID REFERENCES groups(group_id) ON DELETE CASCADE,
    file_name       VARCHAR(255) NOT NULL,
    file_path       TEXT NOT NULL,
    file_size       BIGINT,
    mime_type       VARCHAR(100),
    uploaded_by     UUID REFERENCES users(user_id),
    created_at      TIMESTAMP DEFAULT NOW(),
    updated_at      TIMESTAMP DEFAULT NOW()
);

-- 🏗 9. BẢNG ACTION_LOGS
CREATE TABLE action_logs (
    log_id          UUID PRIMARY KEY DEFAULT gen_random_uuid(),
    user_id         UUID REFERENCES users(user_id),
    action_type     VARCHAR(50) NOT NULL,
    group_id        UUID REFERENCES groups(group_id),
    target_id       UUID,
    description     TEXT,
    created_at      TIMESTAMP DEFAULT NOW()
);