-- Jeu de données commun aux tests (à charger dans une transaction : \i tests/fixtures.sql).
--   alice, bob
--   partie 1 (2026-10-01) : grille 4x4 du sujet, alice (joie, mie = 3) bat bob (lie = 1)
--   partie 2 (2026-10-02) : alice seule, grille 3x3, pas de gagnant, mots accentués
DO $$
DECLARE a bigint; b bigint;
BEGIN
    INSERT INTO player (username, email, password_hash) VALUES ('alice', 'alice@example.com', 'h-alice')
        RETURNING id INTO a;
    INSERT INTO player (username, email, password_hash) VALUES ('bob', 'bob@example.com', 'h-bob')
        RETURNING id INTO b;
    INSERT INTO player_profile (player_id, display_name, is_public) VALUES (a, 'Alice', true), (b, 'Bob', false);

    INSERT INTO game (played_at, data) VALUES ('2026-10-01 12:00:00+00', format($j$
    {
      "schema_version": 1,
      "params": {"rows": 4, "cols": 4, "policy": "standard", "duration_s": 180, "dictionary": "fr_v1"},
      "grid": [["E","U","E","S"],["O","I","N","I"],["I","J","E","L"],["M","I","A","E"]],
      "winner_id": %1$s,
      "players": [
        {"player_id": %1$s, "score": 3, "words": [
          {"word": "joie", "score": 2, "path": [[2,1],[1,0],[1,1],[0,2]], "found_at_ms": 12000},
          {"word": "mie",  "score": 1, "path": [[3,0],[3,1],[2,2]],       "found_at_ms": 30000}]},
        {"player_id": %2$s, "score": 1, "words": [
          {"word": "lie",  "score": 1, "path": [[2,3],[1,3],[2,2]],       "found_at_ms": 45000}]}
      ]
    }$j$, a, b)::jsonb);

    INSERT INTO game (played_at, data) VALUES ('2026-10-02 12:00:00+00', format($j$
    {
      "schema_version": 1,
      "params": {"rows": 3, "cols": 3, "policy": "weighted", "duration_s": 120, "dictionary": "fr_v1"},
      "grid": [["É","L","V"],["T","È","E"],["É","E","R"]],
      "winner_id": null,
      "players": [
        {"player_id": %1$s, "score": 4, "words": [
          {"word": "élève", "score": 3, "path": [[0,0],[0,1],[1,1],[0,2],[1,2]], "found_at_ms": 20000},
          {"word": "été",   "score": 1, "path": [[0,0],[1,0],[2,0]],             "found_at_ms": 50000}]}
      ]
    }$j$, a)::jsonb);
END $$;
