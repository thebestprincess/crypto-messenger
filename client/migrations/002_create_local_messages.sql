PRAGMA foreign_keys = ON;

BEGIN;

CREATE TABLE IF NOT EXISTS local_messages (
    chat_id INTEGER NOT NULL,
    sender_id INTEGER NOT NULL,
    message_id INTEGER NOT NULL,
    sent_at_us INTEGER NOT NULL,
    payload_type INTEGER NOT NULL,
    payload TEXT NOT NULL,
    direction INTEGER NOT NULL,

    PRIMARY KEY (chat_id, sender_id, message_id),
    CONSTRAINT fk_local_messages_local_chats
        FOREIGN KEY (chat_id) REFERENCES local_chats (chat_id)
        ON DELETE RESTRICT,
    CONSTRAINT chk_local_message_ids
        CHECK (chat_id > 0 AND sender_id > 0 AND message_id > 0),
    CONSTRAINT chk_local_message_timestamp
        CHECK (sent_at_us >= 0),
    CONSTRAINT chk_local_message_payload_type
        CHECK (payload_type IN (1, 2)),
    CONSTRAINT chk_local_message_payload
        CHECK (length(CAST(payload AS BLOB)) > 0 AND (payload_type = 1 OR instr(payload, char(0)) = 0)),
    CONSTRAINT chk_local_message_direction
        CHECK (direction IN (1, 2))
) STRICT, WITHOUT ROWID;

CREATE INDEX IF NOT EXISTS idx_local_messages_chat_history
    ON local_messages (chat_id, sent_at_us, sender_id, message_id);

COMMIT;
