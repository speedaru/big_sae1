SET search_path TO boggle;
BEGIN;

-- insertion valide d'un joueur et de son profil
DO $$
DECLARE pid bigint;
BEGIN
    INSERT INTO player (username, email, password_hash)
    VALUES ('alice', 'alice@example.com', '$2y$10$hash') RETURNING id INTO pid;
    INSERT INTO player_profile (player_id, display_name) VALUES (pid, 'Alice');
    ASSERT (SELECT count(*) FROM player) = 1, 'un joueur attendu';
    ASSERT (SELECT count(*) FROM player_profile) = 1, 'un profil attendu';
    ASSERT (SELECT is_public FROM player_profile WHERE player_id = pid) = false,
        'un profil est privé par défaut';
    ASSERT (SELECT created_at FROM player WHERE id = pid) IS NOT NULL, 'created_at renseigné';
END $$;

-- pseudo unique sans tenir compte de la casse
DO $$
DECLARE ok boolean := false;
BEGIN
    BEGIN
        INSERT INTO player (username, email, password_hash)
        VALUES ('ALICE', 'autre@example.com', 'h');
    EXCEPTION WHEN unique_violation THEN ok := true;
    END;
    ASSERT ok, 'ALICE doit être refusé car alice existe';
END $$;

-- email unique sans tenir compte de la casse
DO $$
DECLARE ok boolean := false;
BEGIN
    BEGIN
        INSERT INTO player (username, email, password_hash)
        VALUES ('bob', 'Alice@Example.COM', 'h');
    EXCEPTION WHEN unique_violation THEN ok := true;
    END;
    ASSERT ok, 'un email déjà pris avec une autre casse doit être refusé';
END $$;

-- pseudo trop court
DO $$
DECLARE ok boolean := false;
BEGIN
    BEGIN
        INSERT INTO player (username, email, password_hash) VALUES ('ab', 'ab@example.com', 'h');
    EXCEPTION WHEN check_violation THEN ok := true;
    END;
    ASSERT ok, 'un pseudo de 2 caractères doit être refusé';
END $$;

-- supprimer un joueur supprime son profil
DO $$
BEGIN
    DELETE FROM player WHERE username = 'alice';
    ASSERT (SELECT count(*) FROM player_profile) = 0, 'le profil doit être supprimé en cascade';
END $$;

-- vue publique : seulement les profils publics, sans données sensibles
DO $$
DECLARE p1 bigint; p2 bigint;
BEGIN
    INSERT INTO player (username, email, password_hash) VALUES ('carol', 'carol@example.com', 'h1')
        RETURNING id INTO p1;
    INSERT INTO player (username, email, password_hash) VALUES ('dave', 'dave@example.com', 'h2')
        RETURNING id INTO p2;
    INSERT INTO player_profile (player_id, display_name, is_public) VALUES (p1, 'Carol', true);
    INSERT INTO player_profile (player_id, display_name, is_public) VALUES (p2, 'Dave', false);

    ASSERT (SELECT count(*) FROM public_profile) = 1, 'seul le profil public est visible';
    ASSERT (SELECT username FROM public_profile) = 'carol', 'carol est le profil public';
    ASSERT NOT EXISTS (
        SELECT 1 FROM information_schema.columns
        WHERE table_schema = 'boggle' AND table_name = 'public_profile'
          AND column_name IN ('password_hash', 'email', 'contact')
    ), 'public_profile ne doit exposer ni password_hash, ni email, ni contact';
END $$;

ROLLBACK;
