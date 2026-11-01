SET search_path TO boggle;
BEGIN;
\i tests/fixtures.sql

-- renvoie le plan d'exécution d'une requête sous forme de texte
CREATE FUNCTION pg_temp.explain_plan(q text) RETURNS text LANGUAGE plpgsql AS $$
DECLARE r record; plan text := '';
BEGIN
    FOR r IN EXECUTE 'EXPLAIN ' || q LOOP
        plan := plan || r."QUERY PLAN" || E'\n';
    END LOOP;
    RETURN plan;
END $$;

-- la table n'a que 2 lignes : on interdit le seq scan pour vérifier que l'index est utilisable
SET LOCAL enable_seqscan = off;

-- recherche des parties d'un joueur : index GIN sur data
DO $$
DECLARE a bigint := (SELECT id FROM player WHERE username = 'alice'); plan text;
BEGIN
    plan := pg_temp.explain_plan(format(
        $q$SELECT id FROM game WHERE data @> '{"players":[{"player_id":%s}]}'$q$, a));
    ASSERT plan LIKE '%idx_game_data_gin%', 'le GIN doit servir @> : ' || plan;
    ASSERT (SELECT count(*) FROM game WHERE data @> jsonb_build_object(
        'players', jsonb_build_array(jsonb_build_object('player_id', a)))) = 2,
        'alice a joué 2 parties';
END $$;

-- parties gagnées par un joueur : index d'expression sur winner_id
DO $$
DECLARE a bigint := (SELECT id FROM player WHERE username = 'alice'); plan text;
BEGIN
    plan := pg_temp.explain_plan(format(
        $q$SELECT id FROM game WHERE (data->>'winner_id')::bigint = %s$q$, a));
    ASSERT plan LIKE '%idx_game_winner%', 'idx_game_winner doit servir : ' || plan;
    ASSERT (SELECT count(*) FROM game WHERE (data->>'winner_id')::bigint = a) = 1,
        'alice a gagné 1 partie';
END $$;

-- tri chronologique : index sur played_at
DO $$
DECLARE plan text;
BEGIN
    plan := pg_temp.explain_plan('SELECT id FROM game ORDER BY played_at DESC LIMIT 10');
    ASSERT plan LIKE '%idx_game_played_at%', 'idx_game_played_at doit servir : ' || plan;
END $$;

-- les mots accentués font l'aller-retour JSONB et se retrouvent avec @>
DO $$
BEGIN
    ASSERT (SELECT count(*) FROM game
            WHERE data @> '{"players":[{"words":[{"word":"élève"}]}]}') = 1,
        'élève doit être retrouvé par @>';
    ASSERT (SELECT count(*) FROM game
            WHERE data @> '{"players":[{"words":[{"word":"été"}]}]}') = 1,
        'été doit être retrouvé par @>';
END $$;

ROLLBACK;
