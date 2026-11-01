-- Fonctions stockées. Utilisables comme des tables : SELECT * FROM game_details(42);

-- Détail d'une partie : une ligne par joueur, meilleur score en premier.
-- Un joueur supprimé (RGPD) reste dans l'historique avec le pseudo '[supprimé]'.
-- Un id inconnu donne 0 ligne.
CREATE FUNCTION game_details(p_game_id bigint)
RETURNS TABLE (
    game_id      bigint,
    played_at    timestamptz,
    rows         int,
    cols         int,
    policy       text,
    grid         text,      -- lignes de la grille séparées par un retour à la ligne
    player_id    bigint,
    username     text,
    player_score int,
    word_count   int,
    is_winner    boolean,
    words        jsonb      -- [{"word","score","path","found_at_ms"}, ...]
)
LANGUAGE sql STABLE AS $$
    SELECT g.id,
           g.played_at,
           (g.data #>> '{params,rows}')::int,
           (g.data #>> '{params,cols}')::int,
           g.data #>> '{params,policy}',
           (SELECT string_agg(r.row_text, E'\n' ORDER BY r.ord)
              FROM (SELECT gr.ord,
                           (SELECT string_agg(c.cell, '' ORDER BY c.cord)
                              FROM jsonb_array_elements_text(gr.row_json) WITH ORDINALITY AS c(cell, cord)
                           ) AS row_text
                      FROM jsonb_array_elements(g.data->'grid') WITH ORDINALITY AS gr(row_json, ord)
                   ) AS r),
           (pl.p->>'player_id')::bigint,
           COALESCE(pr.username, '[supprimé]'),
           (pl.p->>'score')::int,
           jsonb_array_length(COALESCE(pl.p->'words', '[]'::jsonb)),
           COALESCE((pl.p->>'player_id')::bigint = (g.data->>'winner_id')::bigint, false),
           COALESCE(pl.p->'words', '[]'::jsonb)
      FROM game g
     CROSS JOIN LATERAL jsonb_array_elements(g.data->'players') AS pl(p)
      LEFT JOIN player pr ON pr.id = (pl.p->>'player_id')::bigint
     WHERE g.id = p_game_id
     ORDER BY (pl.p->>'score')::int DESC, (pl.p->>'player_id')::bigint
$$;

-- Historique d'un joueur, parties les plus récentes d'abord (pagination limit/offset).
-- Le filtre `data @> ...` est servi par idx_game_data_gin.
CREATE FUNCTION player_history(p_player_id bigint, p_limit int DEFAULT 50, p_offset int DEFAULT 0)
RETURNS TABLE (
    game_id      bigint,
    played_at    timestamptz,
    rows         int,
    cols         int,
    player_score int,
    word_count   int,
    is_winner    boolean,
    opponents    int
)
LANGUAGE sql STABLE AS $$
    SELECT g.id,
           g.played_at,
           (g.data #>> '{params,rows}')::int,
           (g.data #>> '{params,cols}')::int,
           (pl.p->>'score')::int,
           jsonb_array_length(COALESCE(pl.p->'words', '[]'::jsonb)),
           COALESCE((g.data->>'winner_id')::bigint = p_player_id, false),
           jsonb_array_length(g.data->'players') - 1
      FROM game g
     CROSS JOIN LATERAL jsonb_array_elements(g.data->'players') AS pl(p)
     WHERE g.data @> jsonb_build_object('players',
               jsonb_build_array(jsonb_build_object('player_id', p_player_id)))
       AND (pl.p->>'player_id')::bigint = p_player_id
     ORDER BY g.played_at DESC, g.id DESC
     LIMIT p_limit OFFSET p_offset
$$;
