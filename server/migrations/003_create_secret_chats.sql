CREATE TYPE chat_state AS ENUM ('created', 'waiting_for_peer', 'active', 'closed');
CREATE TYPE chat_role AS ENUM ('creator', 'member');
CREATE TYPE cipher_algorithm AS ENUM ('camellia128', 'camellia192', 'camellia256', 'rc5_32_12_16', 'rc5_32_20_16', 'rc5_64_20_32');
CREATE TYPE cipher_mode AS ENUM ('ecb', 'cbc', 'pcbc', 'ofb', 'cfb', 'ctr', 'random_delta');
CREATE TYPE padding_mode AS ENUM ('none', 'zeros', 'pkcs7', 'ansi_x923', 'iso_10126');

CREATE TABLE secret_chats (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    name VARCHAR(32) NOT NULL,
    creator_id BIGINT NOT NULL,
    state chat_state NOT NULL DEFAULT 'created',
    algorithm cipher_algorithm NOT NULL,
    cipher_mode cipher_mode NOT NULL,
    padding_mode padding_mode NOT NULL,
    created_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,

    CONSTRAINT chk_chat_name_len
        CHECK (char_length(name) BETWEEN 1 AND 32),
    CONSTRAINT chk_padding_with_cipher_mode
        CHECK (
            (cipher_mode IN ('ofb', 'cfb', 'ctr', 'random_delta') AND padding_mode = 'none')
            OR
            (cipher_mode IN ('ecb', 'cbc', 'pcbc') AND padding_mode IN ('zeros', 'pkcs7', 'ansi_x923', 'iso_10126'))
        ),
    CONSTRAINT fk_secret_chats_users_creator_id
        FOREIGN KEY (creator_id)
        REFERENCES users(id)
        ON DELETE CASCADE
);

CREATE TABLE secret_chat_members (
    chat_id BIGINT NOT NULL,
    user_id BIGINT NOT NULL,
    role chat_role NOT NULL,
    dh_public_key BYTEA DEFAULT NULL,

    PRIMARY KEY (chat_id, user_id),
    CONSTRAINT fk_secret_chat_members_secret_chats_chat_id
        FOREIGN KEY (chat_id)
        REFERENCES secret_chats(id)
        ON DELETE CASCADE,
    CONSTRAINT fk_secret_chat_members_users_user_id
        FOREIGN KEY (user_id)
        REFERENCES users(id)
        ON DELETE CASCADE
);

CREATE INDEX idx_secret_chat_members_user ON secret_chat_members (user_id);
