-- Joueurs, profils et vue publique.
-- password_hash : hash produit par L3 (password_hash PHP) ; jamais de mot de passe en clair.

CREATE TABLE player (
    id            bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    username      text        NOT NULL CHECK (length(username) BETWEEN 3 AND 32),
    email         text        NOT NULL,
    password_hash text        NOT NULL,
    created_at    timestamptz NOT NULL DEFAULT now(),
    last_login_at timestamptz
);

-- unicité sans tenir compte de la casse
CREATE UNIQUE INDEX player_username_lower_key ON player (lower(username));
CREATE UNIQUE INDEX player_email_lower_key    ON player (lower(email));

CREATE TABLE player_profile (
    player_id    bigint  PRIMARY KEY REFERENCES player (id) ON DELETE CASCADE,
    display_name text,
    bio          text,
    avatar_url   text,
    contact      jsonb   NOT NULL DEFAULT '{}',
    is_public    boolean NOT NULL DEFAULT false
);

-- ce que les autres joueurs peuvent voir : profils publics, sans email/hash/contact
CREATE VIEW public_profile AS
SELECT p.id AS player_id, p.username, pp.display_name, pp.bio, pp.avatar_url
FROM player p
JOIN player_profile pp ON pp.player_id = p.id
WHERE pp.is_public;
