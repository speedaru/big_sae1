# boggle_cli — design notes

Command-line front end for the engine, in `src/boggle-engine/src/cli/` (`main.c`, `args.c`, `commands/`). It is **implemented**: `generate`, `validate`, `solve` and `play` all exist. This file describes what the code does today. Updated by reading the code; it was not rebuilt or run for this update.

**Purpose: local testing and playing only.** The PHP web server (L3) does *not* invoke this CLI. It talks to the engine by loading the compiled `boggle` library and calling its exported `BGL_API` functions through FFI. The CLI is also **not** the SAE deliverable: the 6 graded executables are in `apps/`. It is only built by CMake (build A) and is not seen by the professor's Makefile, because that one only compiles `src/*.c` (not recursive). So its argument and output format has no contract to satisfy; convenience for a human matters, wire-format stability doesn't. Its fate (keep or remove once the 6 executables are validated) is still open.

Nothing here is mandated by the subject.

## Shape: one binary, subcommands

```
boggle_cli generate  --rows R --cols C --freq FREQ_FILE
boggle_cli validate  --grid GRID_FILE --dict DICT_FILE --word WORD
boggle_cli solve     --grid GRID_FILE --dict DICT_FILE [--policy standard|weighted]
boggle_cli play      --rows R --cols C --freq FREQ_FILE --dict DICT_FILE [--policy standard|weighted]
```

- `generate`: builds a random grid from the frequency file (`bgl_grid_generate_random`) and prints it with `bgl_grid_print`.
- `validate`: prints the grid, then says whether the word is in the dictionary, then whether it is in the grid (with its path, `(r, c) -> (r, c) -> ...`).
- `solve`: prints the grid, then every word found (`bgl_solve` with a minimum length of 1) with its score and path, then the total score.
- `play`: generates a grid, reads words typed on stdin one per line (a blank line ends the round), checks each one (not a word, not on the grid, already found, or "correct! +N points"), then shows every word of the grid with a `[x]` mark on the ones the player found, and the score as `player / maximum`.

## Arguments

Parsed by `args.c` (a flag name is followed by its value; unknown flags and missing values print the usage text).

- `--rows`, `--cols`: ints.
- `--freq FILE`: frequency file, parsed by the library (`bgl_freq_file_parse` in `frequency.h`): letters or letter pairs such as `QU`, followed by a positive integer weight, comments allowed.
- `--grid FILE`: grid text file, one row per line, one character per column (the 4x4 example of `project_spec.md`: `EUES` / `OINI` / `IJEL` / `MIAE`). Parsed by `grid_parser.c`, which still reads **one character per cell**, so a `QU` cell cannot be written in a grid file.
- `--dict FILE`: passed to `bgl_dict_load`, so it can be a `.txt` or a `.lex`.
- `--word WORD`: the word to check, for `validate`.
- `--policy standard|weighted`: selects `bgl_score_policy(...)`.

Known inconsistency: the usage text shows `--policy` as optional, but `has_required_args` in `args.c` lists it as required for `solve` and `play`, and the commands read it without checking for `NULL`. Either give it a default (`standard`) or fix the usage text.

`--seed` was considered and dropped: `bgl_grid_generate_random` seeds itself, so a reproducible grid needs a new engine entry point taking a seed. Not worth it unless it is needed for tests.

## Output and exit codes

Plain text for a human reader.

- `0`: success. `validate` saying "not in the dictionary" or "not in the grid" is a normal answer, so it exits `0`.
- `1`: any failure (bad usage, missing or invalid grid, dictionary or frequency file). Failures are logged and the usage text is printed on stdout.

This is **not** the exit-code scheme of the 6 SAE executables (`0` / `1` / `2` / `254` / `255`, see `include/boggle/exit_codes.h`).

## Memory

Every subcommand destroys what it created (`bgl_grid_destroy`, `bgl_dict_destroy`, `bgl_vec_destroy`). `BGL_HOOK_ALLOC` is wired into the `boggle_cli` target in `CMakeLists.txt` (Debug builds) so leaks can be caught. Only the argument parser has a unit test (`tests/test_args.c`).

## To check

- The CLI must still compile with the current engine API: `bgl_solve` now takes a `min_length`, grid cells are `BglLetter` and `BglPath` holds up to 32 positions.
- `grid_parser.c` and `QU` cells (see above).
