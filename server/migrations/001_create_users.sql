CREATE TYPE user_status AS ENUM ('created', 'active', 'blocked', 'deleted');

CREATE TABLE users (
    id INT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    login VARCHAR(20) NOT NULL UNIQUE,
    password_hash varchar(128) NOT NULL,
    status user_status NOT NULL DEFAULT 'created',
    created_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,

    CONSTRAINT chk_user_login_length
        CHECK (LENGTH(login) BETWEEN 4 AND 20),
    CONSTRAINT chk_user_password_hash_length
        CHECK (LENGTH(password_hash) > 0)
);
