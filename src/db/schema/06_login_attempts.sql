-- failed logins, L3 counts them to limit password guessing
-- only HMAC-SHA256 digests are stored, never the email or the IP

CREATE TABLE login_attempt (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    email_hash text NOT NULL CHECK (email_hash ~ '^[0-9a-f]{64}$'),
    ip_hash text NOT NULL CHECK (ip_hash ~ '^[0-9a-f]{64}$'),
    attempted_at timestamptz NOT NULL DEFAULT now()
);

CREATE INDEX idx_login_attempt_email ON login_attempt (email_hash, attempted_at);
CREATE INDEX idx_login_attempt_ip ON login_attempt (ip_hash, attempted_at);
