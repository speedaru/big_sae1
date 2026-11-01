SET search_path TO boggle;
BEGIN;
\i tests/fixtures.sql

-- alice : 2 parties, la plus récente d'abord
DO $$
DECLARE a bigint := (SELECT id FROM player WHERE username = 'alice'); r record;
BEGIN
    ASSERT (SELECT count(*) FROM player_history(a)) = 2, 'alice a 2 parties';

    SELECT * INTO r FROM player_history(a) LIMIT 1;
    ASSERT r.played_at = '2026-10-02 12:00:00+00', 'la partie 2 (récente) d''abord';
    ASSERT r.rows = 3 AND r.cols = 3, 'dimensions de la partie 2';
    ASSERT r.player_score = 4 AND r.word_count = 2, 'score et mots de la partie 2';
    ASSERT NOT r.is_winner, 'pas de gagnant dans la partie 2';
    ASSERT r.opponents = 0, 'partie solo : 0 adversaire';

    SELECT * INTO r FROM player_history(a) OFFSET 1 LIMIT 1;
    ASSERT r.played_at = '2026-10-01 12:00:00+00', 'la partie 1 ensuite';
    ASSERT r.player_score = 3 AND r.is_winner AND r.opponents = 1, 'alice gagne contre 1 adversaire';
END $$;

-- bob : 1 partie perdue
DO $$
DECLARE b bigint := (SELECT id FROM player WHERE username = 'bob'); r record;
BEGIN
    ASSERT (SELECT count(*) FROM player_history(b)) = 1, 'bob a 1 partie';
    SELECT * INTO r FROM player_history(b);
    ASSERT r.player_score = 1 AND NOT r.is_winner AND r.opponents = 1, 'bob perd contre 1 adversaire';
END $$;

-- pagination
DO $$
DECLARE a bigint := (SELECT id FROM player WHERE username = 'alice');
BEGIN
    ASSERT (SELECT count(*) FROM player_history(a, 1)) = 1, 'limit 1';
    ASSERT (SELECT played_at FROM player_history(a, 1, 1)) = '2026-10-01 12:00:00+00', 'offset 1 = partie la plus ancienne';
END $$;

-- joueur sans partie / id inconnu : 0 ligne, pas d'erreur
DO $$
BEGIN
    ASSERT (SELECT count(*) FROM player_history(-1)) = 0, 'aucune partie pour un id inconnu';
END $$;

-- la fonction utilise l'index GIN (le plan est celui de la requête interne)
DO $$
DECLARE a bigint := (SELECT id FROM player WHERE username = 'alice'); plan text := ''; r record;
BEGIN
    SET LOCAL enable_seqscan = off;
    FOR r IN EXECUTE format(
        $q$EXPLAIN SELECT id FROM game WHERE data @> jsonb_build_object(
           'players', jsonb_build_array(jsonb_build_object('player_id', %s::bigint)))$q$, a)
    LOOP plan := plan || r."QUERY PLAN" || E'\n'; END LOOP;
    ASSERT plan LIKE '%idx_game_data_gin%', 'le filtre de player_history doit pouvoir utiliser le GIN : ' || plan;
END $$;

ROLLBACK;
