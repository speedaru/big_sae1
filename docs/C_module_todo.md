Done:
1. ✅ Random grid generation (grid.c + random.c, weighted letter frequencies, tested).
2. ✅ Word validity check (validator.c, DFS with backtracking + reuse prevention, tested against the spec's own example).
3. ✅ Supporting infra: trie, tokenizer, file I/O, dictionary loading — all tested.
4. ✅ Solver (src/solver.c — currently empty, tests/test_solver.c empty). Header (solver.h) is already sketched: bgl_solve(grid, dict) should exhaustively find every dictionary word reachable as a valid path, returning a BglWordList. This reuses the same path-finding logic as the validator but needs to search from every starting cell for every candidate word — the natural implementation is either (a) walking the trie alongside a DFS over the grid (prune as soon as no trie prefix matches, much faster), or (b) checking every dictionary word via bgl_validate_word (simpler but potentially slow for large dictionaries). Given you have a working trie already, option (a) is the better fit and also gives you bgl_dict_has_prefix/trie-walk for pruning.

Left to do:

5. Scoring (src/score.c — currently empty, tests/test_score.c empty). Header already defines BglScorePolicy with STANDARD/WEIGHTED/CUSTOM kinds and a function-pointer-based compute. Needs bgl_score_policy_standard(), bgl_score_policy_weighted(), bgl_score_word(), bgl_score_word_list() implemented.
6. CLI (src/cli/main.c — currently just a hardcoded demo that generates and prints a random grid). Needs to become an actual command-line front end wiring together grid generation, dictionary loading, validation, solving, and scoring — this is what L3 (the PHP server) will actually invoke as a subprocess per the architecture notes, so its interface (args in, output format out) matters for integration later.

Given the dependency chain (solver depends on validator's path logic + dictionary; score depends on the solver's BglWordList/BglFoundWord; CLI depends on all three), the natural next step is the solver. Want to start there?
