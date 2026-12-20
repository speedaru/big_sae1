-- Recrée le schéma puis exécute tous les tests. À lancer depuis src/db/ :
--   psql -v ON_ERROR_STOP=1 -d boggle_dev -f tests/run_all.sql
\i setup.sql
\i tests/test_players.sql
\i tests/test_games.sql
\i tests/test_indexes.sql
\i tests/test_game_details.sql
\i tests/test_player_history.sql
\i tests/test_login_attempts.sql
