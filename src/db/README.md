# Module BDD (L2) — PostgreSQL

Base de données du projet Boggle : utilisateurs, profils et historique des parties (JSONB).

## Prérequis

- PostgreSQL ≥ 15 (développé avec 18).
- Une base vide, par exemple `boggle_dev` (`createdb boggle_dev`).
- Connexion via les variables d'environnement standard (`PGHOST`, `PGPORT`, `PGUSER`, `PGPASSWORD`)
  ou un fichier `pgpass.conf`. **Ne jamais mettre de mot de passe dans le dépôt.**

## Commandes

Toutes depuis `src/db/` (les `\i` sont relatifs au répertoire courant) :

```
# recrée le schéma `boggle` (supprime les données !)
psql -v ON_ERROR_STOP=1 -d boggle_dev -f setup.sql

# recrée le schéma puis lance tous les tests
psql -v ON_ERROR_STOP=1 -d boggle_dev -f tests/run_all.sql
```

Les tests sont des blocs `DO` avec `ASSERT` ; une erreur psql = un test en échec.

## Structure

```
setup.sql          drop/create du schéma + inclusion de schema/*.sql
schema/            tables, index, fonctions
tests/             run_all.sql + test_*.sql + fixtures.sql
```

## Fonctions stockées

Utilisables comme des tables dans un `SELECT` :

```sql
-- détail d'une partie : une ligne par joueur, meilleur score en premier
SELECT * FROM game_details(42);
-- colonnes : game_id, played_at, rows, cols, policy, grid, player_id, username,
--            player_score, word_count, is_winner, words (jsonb)

-- historique d'un joueur, parties récentes d'abord (limit 50, offset 0 par défaut)
SELECT * FROM player_history(7, 20, 0);
-- colonnes : game_id, played_at, rows, cols, player_score, word_count, is_winner, opponents
```

Un id inconnu renvoie 0 ligne. Un joueur supprimé apparaît comme `[supprimé]` dans `game_details`.

## Tentatives de connexion

`login_attempt` garde les échecs de connexion pour limiter les essais (utilisée par L3). L'email et l'IP sont
stockés en empreinte HMAC-SHA256 (64 caractères hexadécimaux), jamais en clair : la base refuse toute autre forme.
L3 supprime les lignes anciennes.

## Index JSON

- `idx_game_data_gin` : GIN `jsonb_path_ops` sur `game.data`, pour les requêtes `data @> '{...}'`
  (ex. `data @> '{"players":[{"player_id":7}]}'`). Les opérateurs `?`, `->>` ne l'utilisent pas.
- `idx_game_winner` : btree sur `(data->>'winner_id')::bigint`.
- `idx_game_played_at` : btree sur `played_at DESC`.

## Forme du JSON `game.data` (version 1)

```json
{
  "schema_version": 1,
  "params": {"rows": 4, "cols": 4, "policy": "standard", "duration_s": 180, "dictionary": "fr_v1"},
  "grid": [["E","U","E","S"],["O","I","N","I"],["I","J","E","L"],["M","I","A","E"]],
  "winner_id": 1,
  "players": [
    {"player_id": 1, "score": 5,
     "words": [{"word": "joie", "score": 2, "path": [[2,1],[1,0],[1,1],[0,2]], "found_at_ms": 12000}]}
  ]
}
```

- `grid` : tableau de lignes, une cellule = une chaîne (pour autoriser « Qu »).
- `winner_id` : `null` en cas d'égalité ou de partie solo.
- `path` : liste de couples `[ligne, colonne]` (indices à partir de 0).
- Les joueurs ne sont **pas** liés par clé étrangère : supprimer un joueur conserve l'historique.
