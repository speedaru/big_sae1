# boggle_cli — design notes

Command-line front end for the engine (`src/cli/main.c`). This is the last
piece of L1 (see `docs/C_module_todo.md`) and, per the architecture notes in
`docs/project_spec.md` ("L1 → L3"), it's also the integration point with the
PHP web server: L3 launches this executable as a subprocess and reads its
output, so the argument/output contract here matters beyond local testing.

Nothing below is mandated by the subject (`docs/project_spec.md:166` lists
"exact scoring policies" as an open question, and the CLI interface isn't
specified at all) — this is a proposed shape to implement, not a spec to
reverse-engineer.

## Shape: one binary, subcommands

Mirrors how the engine's own responsibilities split (grid gen / validate /
solve / score), so each subcommand maps ~1:1 to an existing header:

```
boggle_cli generate  --rows R --cols C --freq FREQ_FILE
boggle_cli validate  --grid GRID_FILE --dict DICT_FILE --word WORD
boggle_cli solve     --grid GRID_FILE --dict DICT_FILE [--policy standard|weighted]
boggle_cli play      --rows R --cols C --freq FREQ_FILE --dict DICT_FILE [--policy standard|weighted]
```

- `generate` — wraps `bgl_grid_create` + `bgl_grid_generate_random`
  (`grid.h`). Prints the grid. Useful standalone for L3 to fetch a fresh
  board to show players before anyone has typed a word.
- `validate` — wraps `bgl_validate_word` (`validator.h`). One word in, a
  yes/no (+ path) out. This is what L3 calls every time a player submits a
  word during a live round.
- `solve` — wraps `bgl_solve` (`solver.h`) + optionally `bgl_score_word_list`
  (`score.h`) if `--policy` is given. Used for computing the maximum
  possible score / revealing all valid words at end-of-round.
- `play` — convenience command that does generate → solve → score in one
  call, for local testing/demoing without needing a grid file yet.

Only implement `generate`, `validate`, `solve` to start — `play` is optional
sugar, add it last if there's time.

## Arguments

- `--rows`, `--cols`: ints, passed straight to `bgl_grid_create(rows, cols)`.
- `--freq FILE`: path to a letter-frequency file, parsed into
  `BglLetterFrequency[]` for `bgl_grid_generate_random`. Format: one
  `LETTER WEIGHT` pair per line (e.g. `a 8.2`), reusing the tokenizer
  already in `src/tokenizer.c` rather than writing a new parser.
- `--grid FILE`: path to a text file holding a grid to load, one row per
  line, one character per column (e.g. the 4x4 example in
  `project_spec.md`: `EUES` / `OINI` / `IJEL` / `MIAE`). Parse into a
  `BglGrid` via `bgl_grid_create` + `bgl_grid_set` per cell — there's no
  existing grid-file loader, this would be new CLI-local code, not an
  engine API addition.
- `--dict FILE`: passed straight to `bgl_dict_load` (`dictionary.h`).
- `--word WORD`: the word to check, for `validate`.
- `--policy standard|weighted`: selects `bgl_score_policy(BGL_SCORE_STANDARD)`
  or `bgl_score_policy(BGL_SCORE_WEIGHTED)` (`score.h`). Default: `standard`.
- `--seed N`: **drop this for now.** `bgl_grid_generate_random`
  (`src/grid.c`) always calls `bgl_random_seed_auto` internally — there's no
  parameter to inject a seed, even though `random.h` exposes
  `bgl_random_seed(rng, seed, sequence)` for exactly this purpose at a lower
  level. Passing a seed through the CLI would need a new engine entry point
  (e.g. `bgl_grid_generate_random_seeded(...)`) or exposing the `BglRandom`
  construction to callers — an engine change, not just a CLI one. Not worth
  it unless reproducible grids in tests/demos actually turn out to matter.

## Output format

Needs to be something L3 (PHP) can parse without ambiguity. Two options:

1. **Plain, line-oriented text** — simplest to implement in C with no
   dependencies, easy to parse from PHP with `explode("\n", ...)`. E.g. for
   `solve`:
   ```
   WORD SCORE
   joie 2
   miel 3
   ...
   TOTAL 17
   ```
2. **JSON** — nicer to consume from PHP (`json_decode`), but needs either a
   small hand-rolled JSON writer or a C JSON library dependency.

Recommendation: start with (1) for L1's own testing needs; only move to (2)
once L3 exists and you know what's actually convenient on that side —
building a JSON writer now for a consumer that doesn't exist yet is
premature.

Whatever format is picked, keep it consistent across all subcommands and
document it here once decided.

## Exit codes

- `0`: success.
- `1`: bad usage (missing/invalid arguments) — print a usage message to
  stderr.
- `2`: input error (grid file, dict file, or freq file missing/malformed).

`validate`'s word-is-valid/invalid result is **not** an exit code — it's
part of the normal output (e.g. `VALID` / `INVALID` line, or exit 0 either
way with the answer in stdout). A missing dictionary is a CLI error: an
invalid word is a normal, successful answer to the question asked.

## Memory

Every subcommand must destroy whatever it created before returning
(`bgl_grid_destroy`, `bgl_dict_destroy`, `bgl_word_list_destroy` +
`BGL_FREE`) — `BGL_HOOK_ALLOC` is already wired into the `boggle_cli` target
in `CMakeLists.txt` (Debug builds), so leaks are catchable the same way the
test suite catches them, even though the CLI itself has no automated tests.
