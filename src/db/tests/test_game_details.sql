SET search_path TO boggle;
BEGIN;
\i tests/fixtures.sql

-- partie 1 : une ligne par joueur, le meilleur score en premier
DO $$
DECLARE g1 bigint := (SELECT id FROM game WHERE played_at = '2026-10-01 12:00:00+00'); r record;
BEGIN
    ASSERT (SELECT count(*) FROM game_details(g1)) = 2, 'deux lignes (un par joueur)';

    SELECT * INTO r FROM game_details(g1) LIMIT 1;
    ASSERT r.username = 'alice', 'alice (3 pts) en premier, trouvé : ' || r.username;
    ASSERT r.game_id = g1, 'game_id';
    ASSERT r.rows = 4 AND r.cols = 4, 'dimensions 4x4';
    ASSERT r.policy = 'standard', 'politique standard';
    ASSERT r.grid = E'EUES\nOINI\nIJEL\nMIAE', 'grille aplatie : ' || r.grid;
    ASSERT r.player_score = 3, 'score alice';
    ASSERT r.word_count = 2, 'alice a 2 mots';
    ASSERT r.is_winner, 'alice a gagné';
    ASSERT r.words @> '[{"word":"joie"}]', 'words contient joie';

    SELECT * INTO r FROM game_details(g1) OFFSET 1 LIMIT 1;
    ASSERT r.username = 'bob' AND NOT r.is_winner AND r.player_score = 1 AND r.word_count = 1,
        'bob perd avec 1 mot';
END $$;

-- partie 2 : pas de gagnant, mots accentués
DO $$
DECLARE g2 bigint := (SELECT id FROM game WHERE played_at = '2026-10-02 12:00:00+00'); r record;
BEGIN
    ASSERT (SELECT count(*) FROM game_details(g2)) = 1, 'une ligne';
    SELECT * INTO r FROM game_details(g2);
    ASSERT NOT r.is_winner, 'winner_id null : personne ne gagne';
    ASSERT r.policy = 'weighted' AND r.rows = 3 AND r.cols = 3, 'paramètres de la partie 2';
    ASSERT r.words @> '[{"word":"élève"}]', 'élève présent';
    ASSERT r.grid = E'ÉLV\nTÈE\nÉER', 'grille accentuée : ' || r.grid;
END $$;

-- id inexistant : 0 ligne, aucune erreur
DO $$
BEGIN
    ASSERT (SELECT count(*) FROM game_details(-1)) = 0, 'aucune ligne pour un id inconnu';
END $$;

-- joueur supprimé : la ligne reste, pseudo masqué
DO $$
DECLARE g1 bigint := (SELECT id FROM game WHERE played_at = '2026-10-01 12:00:00+00');
BEGIN
    DELETE FROM player WHERE username = 'bob';
    ASSERT (SELECT count(*) FROM game_details(g1)) = 2, 'la ligne de bob reste dans l''historique';
    ASSERT (SELECT count(*) FROM game_details(g1) WHERE username = '[supprimé]') = 1,
        'bob apparaît comme [supprimé]';
END $$;

-- utilisable comme une simple table dans un SELECT
DO $$
DECLARE g1 bigint := (SELECT id FROM game WHERE played_at = '2026-10-01 12:00:00+00');
BEGIN
    ASSERT (SELECT sum(player_score) FROM game_details(g1) WHERE word_count > 0) = 4, 'SELECT/WHERE/agrégat';
END $$;

ROLLBACK;
