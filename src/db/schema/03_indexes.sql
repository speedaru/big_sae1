-- Index sur game.data (JSONB)

-- requêtes de containment `data @> '{...}'` (ex. parties d'un joueur) ;
-- jsonb_path_ops : plus compact et plus rapide que jsonb_ops, ne supporte que @> / @? / @@
CREATE INDEX idx_game_data_gin ON game USING gin (data jsonb_path_ops);

-- parties gagnées par un joueur : (data->>'winner_id')::bigint = N
CREATE INDEX idx_game_winner ON game (((data->>'winner_id')::bigint));

-- historique récent d'abord
CREATE INDEX idx_game_played_at ON game (played_at DESC);
