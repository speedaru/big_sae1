-- Password reset tokens, issued by L3 (PHP).
-- Only the SHA-256 hash of the token is stored: a leaked table cannot be used to reset anyone's password.
-- A token is valid while used_at IS NULL and expires_at is in the future; it can be consumed once.

CREATE TABLE password_reset (
    id         bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    player_id  bigint      NOT NULL REFERENCES player (id) ON DELETE CASCADE,
    token_hash text        NOT NULL UNIQUE,
    created_at timestamptz NOT NULL DEFAULT now(),
    expires_at timestamptz NOT NULL,
    used_at    timestamptz,
    CHECK (expires_at > created_at)
);

-- "latest token of this player" (request throttling) and invalidation of a player's pending tokens
CREATE INDEX idx_password_reset_player ON password_reset (player_id, created_at DESC);
