-- Parties : une ligne par partie, tout le contenu (grille, paramètres, joueurs, mots, scores)
-- est dans `data` (JSONB). Forme décrite dans src/db/README.md.
-- Pas de clé étrangère vers player : l'historique survit à la suppression d'un joueur (RGPD).

CREATE TABLE game (
    id        bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    played_at timestamptz NOT NULL DEFAULT now(),
    data      jsonb       NOT NULL,
    -- COALESCE : un CHECK qui vaut NULL (clé absente) passerait sinon
    CONSTRAINT game_data_shape CHECK (coalesce(
        jsonb_typeof(data) = 'object'
        AND data->>'schema_version' = '1'
        AND jsonb_typeof(data->'params')  = 'object'
        AND jsonb_typeof(data->'grid')    = 'array'
        AND jsonb_typeof(data->'players') = 'array',
        false
    ))
);
