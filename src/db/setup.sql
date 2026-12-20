-- Recrée le schéma `boggle` de zéro. À lancer depuis src/db/ (les \i sont relatifs).
-- Attention : supprime toutes les données du schéma.
DROP SCHEMA IF EXISTS boggle CASCADE;
CREATE SCHEMA boggle;
SET search_path TO boggle;

\i schema/01_players.sql
\i schema/02_games.sql
\i schema/03_indexes.sql
\i schema/04_functions.sql
\i schema/05_password_reset.sql
\i schema/06_login_attempts.sql
