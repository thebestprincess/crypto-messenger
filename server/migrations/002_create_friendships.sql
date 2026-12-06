CREATE TYPE friendship_status AS ENUM ('pending', 'accepted', 'declined', 'blocked', 'deleted');

CREATE TABLE friendships (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    sender_id BIGINT NOT NULL,
    receiver_id BIGINT NOT NULL,
    blocker_id BIGINT DEFAULT NULL,
    status friendship_status NOT NULL DEFAULT 'pending',
    created_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,

    CONSTRAINT chk_sender_receiver_different
        CHECK (sender_id <> receiver_id),
    CONSTRAINT chk_blocker_is_sender_or_receiver
        CHECK (blocker_id IS NULL OR blocker_id = sender_id OR blocker_id = receiver_id),
    CONSTRAINT chk_blocker_only_on_blocked
        CHECK (
            (status = 'blocked' AND blocker_id IS NOT NULL)
            OR
            (status <> 'blocked' AND blocker_id IS NULL)
        ),
    CONSTRAINT fk_friendships_users_sender
        FOREIGN KEY (sender_id)
        REFERENCES users(id)
        ON DELETE CASCADE,
    CONSTRAINT fk_friendships_users_receiver
        FOREIGN KEY (receiver_id)
        REFERENCES users(id)
        ON DELETE CASCADE,
    CONSTRAINT fk_friendships_users_blocker
        FOREIGN KEY (blocker_id)
        REFERENCES users(id)
        ON DELETE CASCADE
);

CREATE UNIQUE INDEX uq_idx_friendship_pair_active
ON friendships (LEAST(sender_id, receiver_id), GREATEST(sender_id, receiver_id));

CREATE INDEX idx_friendships_receiver_status
ON friendships (receiver_id, status);

CREATE INDEX idx_friendships_sender_status
ON friendships (sender_id, status);
