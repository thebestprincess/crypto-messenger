CREATE TABLE IF NOT EXISTS local_chats (
    chat_id INTEGER NOT NULL,
    peer_id INTEGER NOT NULL,
    algorithm TEXT NOT NULL,
    mode TEXT NOT NULL,
    padding TEXT NOT NULL,
    state INTEGER NOT NULL,
    unread_count INTEGER NOT NULL DEFAULT 0,
    name TEXT NOT NULL,

    PRIMARY KEY (chat_id),
    CONSTRAINT chk_local_chat_id
        CHECK (chat_id > 0),
    CONSTRAINT chk_local_chat_peer_id
        CHECK (peer_id > 0),
    CONSTRAINT chk_local_chat_name_len
        CHECK (length(CAST(name AS BLOB)) BETWEEN 1 AND 32),
    CONSTRAINT chk_local_chat_state
        CHECK (state BETWEEN 0 AND 3),
    CONSTRAINT chk_local_chat_algorithm
        CHECK (algorithm IN (
            'camellia128', 'camellia192', 'camellia256', 'rc5_32_12_16', 'rc5_32_20_16', 'rc5_64_20_32'
        )),
    CONSTRAINT chk_local_chat_padding_with_cipher_mode
        CHECK (
            (mode IN ('ofb', 'cfb', 'ctr', 'random_delta') AND padding = 'none')
            OR
            (mode IN ('ecb', 'cbc', 'pcbc') AND padding IN ('zeros', 'ansi_x923', 'pkcs7', 'iso_10126'))
        ),
    CONSTRAINT chk_local_chat_unread_count
        CHECK (unread_count >= 0),
    CONSTRAINT chk_local_chat_state_with_unread
        CHECK (unread_count = 0 OR state IN (2, 3))
) STRICT, WITHOUT ROWID;
