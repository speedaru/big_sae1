# boggle-engine

L1 game engine of the Boggle SAE, written in C: grid generation, word validation, solver, scoring and a binary dictionary format. One set of sources, two builds.

| | Build A: platform | Build B: SAE L1 deliverable |
|---|---|---|
| Tool | CMake | the professor's `Makefile` (unchanged) |
| Output | `boggle` shared library (called from PHP via FFI), dev CLI `boggle_cli`, unit tests | 6 executables in `bin/` |
| Sources | `src/*.c` (+ `src/cli/` for the CLI) | `src/*.c` + `apps/*.c` (one `main` each) |


## Layout

```
apps/            one main() per SAE executable
include/boggle/  public headers
src/             library sources (flat: the Makefile uses wildcard src/*.c); trie.h and lex.h are internal (the .lex byte format: docs/l1/lex_format.md)
src/cli/         dev CLI (CMake build only)
tests/           unit tests (CMake / ctest) and fixtures
Makefile         the professor's, unchanged
CMakeLists.txt   platform build
build.py         helper for the CMake build
generate.py      helper for the CMake build
build_sae.py     helper for the Makefile build
```

## Build

CMake (library, `boggle_cli`, tests and, with `BOGGLE_BUILD_SAE_APPS` ON, the apps). `generate.py` configures a `build/` directory with Ninja, `build.py` builds it (`-t` picks a target, `-c` cleans first):

```bash
python3 generate.py
python3 build.py
```

The SAE executables with the professor's Makefile (`python3 build_sae.py --help` lists the options: one target, `--lib` to compile only `src/*.c`, `-c` for a clean build):

```bash
python3 build_sae.py
```

The Makefile build uses `gcc -Wall -Wextra -Werror -Iinclude -O2 -MMD` with no extra `-D`. It has only been run on Windows (MinGW) and, for the library alone, on an Ubuntu VM; see `docs/l1/status.md`.

## The 6 executables

| Executable | Usage | Output / exit code |
|---|---|---|
| `dictionnary_build` | `dictionnary_build dico.txt dico.lex` | no output |
| `dictionnary_lookup` | `dictionnary_lookup dico.lex MOT` | no output; `0` word, `1` prefix, `2` absent |
| `grid_build` | `grid_build frequences.txt L C` | the grid on one line, cells separated by spaces |
| `grid_path` | `grid_path MOT L C cells...` | flat indices and `0` if present, `1` and no output if not |
| `solve` | `solve dico.lex MIN L C cells...` | all words on one line separated by spaces |
| `score` | `score MOT...` | the score |

Every executable called with the single argument `author` prints the author name(s). Other exit codes: `254` bad arguments, `255` file error (and `author`).

## Code comments

- Most of the time, don't comment. Clear names and small functions come first.
- Otherwise, one short sentence (1-2 lines max) saying what or why.
- Keep paragraphs for the really complex parts (tricky algorithm, subtle
  invariant, non-obvious workaround).
- Simple functions like `bgl_author_requested` don't need a long doc block.
