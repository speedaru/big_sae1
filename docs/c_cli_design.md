# boggle_cli — design notes

Command-line front end for the engine (`src/cli/main.c`). This is the last
piece of L1 (see `docs/C_module_todo.md`).

**Purpose: local testing and playing only.** The PHP web server (L3) does
*not* invoke this CLI — it talks to the engine directly by loading the
compiled `boggle` DLL and calling its exported `BGL_API` functions through
FFI (PHP-FFI or a thin extension), not by launching a subprocess and parsing
text output. So the CLI's argument/output format has no integration contract
to satisfy: its only job is to let you exercise grid generation, validation,
solving, and scoring from a terminal — to sanity-check the engine and
actually play a round of Boggle solo — while developing/debugging L1 in
isolation from L3. Keep that in mind when deciding how much polish an option
deserves: convenience for a human typing commands matters here, wire-format
stability doesn't.

Nothing below is mandated by the subject (`docs/project_spec.md` doesn't
specify a CLI at all) — this is a proposed shape to implement, not a spec to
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
  (`grid.h`). Prints the grid. Quick way to eyeball that weighted random
  generation looks sane without firing up a debugger.
- `validate` — wraps `bgl_validate_word` (`validator.h`). One word in, a
  yes/no (+ path) out. Handy for manually poking at edge cases (reuse
  prevention, adjacency) against a fixed grid file.
- `solve` — wraps `bgl_solve` (`solver.h`) + optionally `bgl_score_word_list`
  (`score.h`) if `--policy` is given. Dumps every word the solver finds on a
  grid, so you can eyeball it against what you'd expect by hand.
- `play` — the actual "play a round of Boggle in the console" command:
  generate → let you type words interactively → validate each as you go →
  reveal the solver's full list and your score at the end. This is the one
  that makes the CLI useful as more than a debugging harness — it's a real,
  if bare-bones, single-player game loop.

Implement `generate`, `validate`, `solve` first (they're thin wrappers and
double as ad-hoc tests of the engine); `play` last since it's the only one
with actual interactive-loop logic to write.

## Arguments

- `--rows`, `--cols`: ints, passed straight to `bgl_grid_create(rows, cols)`.
- `--freq FILE`: path to a letter-frequency file, parsed into
  `BglLetterFrequency[]` for `bgl_grid_generate_random`. Format: one
  `LETTER WEIGHT` pair per line (e.g. `a 8.2`). This is CLI-local parsing
  code (there's no existing frequency-file loader in the engine); splitting
  each line into letter/weight can reuse `src/tokenizer.c` the same way
  `dictionary.c` already does for its own file format.
- `--grid FILE`: path to a text file holding a grid to load, one row per
  line, one character per column (e.g. the 4x4 example in
  `project_spec.md`: `EUES` / `OINI` / `IJEL` / `MIAE`). Parse into a
  `BglGrid` via `bgl_grid_create` + `bgl_grid_set` per cell — also new
  CLI-local code, not an engine API addition.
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
  it unless reproducible grids in manual tests actually turn out to matter.

Argument parsing itself: `BglTokenizer` splits *one buffer* by a delimiter,
which isn't the right tool here — `argv` arrives from the OS already split
into separate strings, so there's no buffer to tokenize at that level. This
needs a small amount of new, CLI-local code: scan `argv` for known flag
names (`--rows`, `--dict`, ...), consume the following `argv` entry as each
flag's value, convert types where needed (`atoi` for `--rows`/`--cols`), and
report a usage message for anything missing/unrecognized. The tokenizer can
still be reused *inside* that code for any option whose own value needs
splitting (e.g. parsing each line of a `--freq` file into letter/weight), the
same way `dictionary.c` uses it today — just not for `argv` itself.

## Output format

Purely for a human reading a terminal — since PHP never parses this CLI's
output (it talks to the DLL directly, see above), there's no external
consumer to design a stable wire format for. Plain, line-oriented text is
enough, e.g. for `solve`:

```
WORD SCORE
joie 2
miel 3
...
TOTAL 17
```

If it ever turns out to be useful to script against the CLI's output
locally (e.g. a shell script driving `solve` for a quick regression check),
this can stay simple text — no need to reach for JSON or any other
structured format for a human-facing debug tool.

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
