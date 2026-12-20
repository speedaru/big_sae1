SET search_path TO boggle;
BEGIN;

-- the date is filled in and recent attempts can be counted by email and by IP
DO $$
BEGIN
    INSERT INTO login_attempt (email_hash, ip_hash) VALUES (repeat('a', 64), repeat('1', 64));
    INSERT INTO login_attempt (email_hash, ip_hash) VALUES (repeat('a', 64), repeat('2', 64));
    INSERT INTO login_attempt (email_hash, ip_hash, attempted_at)
    VALUES (repeat('a', 64), repeat('1', 64), now() - interval '2 hours');

    ASSERT (SELECT count(*) FROM login_attempt
            WHERE email_hash = repeat('a', 64) AND attempted_at > now() - interval '15 minutes') = 2,
        'two recent attempts expected for this email';
    ASSERT (SELECT count(*) FROM login_attempt
            WHERE ip_hash = repeat('1', 64) AND attempted_at > now() - interval '15 minutes') = 1,
        'one recent attempt expected for this IP';
END $$;

-- a clear email or IP must be refused
DO $$
DECLARE ok boolean := false;
BEGIN
    BEGIN
        INSERT INTO login_attempt (email_hash, ip_hash) VALUES ('alice@example.com', repeat('1', 64));
    EXCEPTION WHEN check_violation THEN ok := true;
    END;
    ASSERT ok, 'a clear email must be refused';

    ok := false;
    BEGIN
        INSERT INTO login_attempt (email_hash, ip_hash) VALUES (repeat('a', 64), '127.0.0.1');
    EXCEPTION WHEN check_violation THEN ok := true;
    END;
    ASSERT ok, 'a clear IP must be refused';
END $$;

ROLLBACK;
