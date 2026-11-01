SET search_path TO boggle;
BEGIN;
\i tests/fixtures.sql

-- les fixtures sont bien là et lisibles avec les opérateurs JSON
DO $$
BEGIN
    ASSERT (SELECT count(*) FROM game) = 2, 'deux parties attendues';
    ASSERT (SELECT data->'params'->>'rows' FROM game WHERE played_at = '2026-10-01 12:00:00+00') = '4',
        'rows = 4 pour la partie 1';
    ASSERT (SELECT data #>> '{grid,0,0}' FROM game WHERE played_at = '2026-10-01 12:00:00+00') = 'E',
        'première cellule = E';
    ASSERT (SELECT jsonb_array_length(data->'players') FROM game WHERE played_at = '2026-10-01 12:00:00+00') = 2,
        'deux joueurs dans la partie 1';
END $$;

-- JSON malformé refusé : objet vide
DO $$
DECLARE ok boolean := false;
BEGIN
    BEGIN
        INSERT INTO game (data) VALUES ('{}');
    EXCEPTION WHEN check_violation THEN ok := true;
    END;
    ASSERT ok, '{} doit être refusé';
END $$;

-- JSON malformé refusé : clé players absente
DO $$
DECLARE ok boolean := false;
BEGIN
    BEGIN
        INSERT INTO game (data) VALUES ('{"schema_version":1,"params":{},"grid":[]}');
    EXCEPTION WHEN check_violation THEN ok := true;
    END;
    ASSERT ok, 'players absent doit être refusé';
END $$;

-- JSON malformé refusé : players n'est pas un tableau
DO $$
DECLARE ok boolean := false;
BEGIN
    BEGIN
        INSERT INTO game (data) VALUES ('{"schema_version":1,"params":{},"grid":[],"players":"x"}');
    EXCEPTION WHEN check_violation THEN ok := true;
    END;
    ASSERT ok, 'players non tableau doit être refusé';
END $$;

-- un JSON qui n'est pas un objet est refusé
DO $$
DECLARE ok boolean := false;
BEGIN
    BEGIN
        INSERT INTO game (data) VALUES ('[1,2,3]');
    EXCEPTION WHEN check_violation THEN ok := true;
    END;
    ASSERT ok, 'un tableau JSON à la racine doit être refusé';
END $$;

ROLLBACK;
