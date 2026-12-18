# `.lex` dictionary format

The `.lex` file is the binary dictionary of the L1 engine. `dictionnary_build` (`bgl_dict_build`) writes it from a text dictionary; `dictionnary_lookup`, `solve` and the rest of the engine open it with `bgl_dict_open` and read the cells when they need them. It stores a child-sibling tree of letters (a trie) as a flat array of cells, as in the professor's TP (`docs/l1/subject/arbre_lex_pour_moteur/`), plus one extra field: the word weight (L1 bis).

The code is `src/lex.c` and `src/trie.h` (`BglLexHeader`, `BglLexCell`), both internal. This file is the reference for anything else that has to read or write a `.lex` (Java for the weighted dictionary, PHP).

## Byte layout

The file is a header followed by the cells, nothing else (no checksum, no trailer):

```
file size = 16 + 24 * cell_count
```

**Integers and doubles are stored raw, in the machine's byte order** (the C structs are copied as they are). On x86-64 and ARM that means **little-endian**; a reader in another language must read little-endian values. There is no byte order marker.

### Header (16 bytes, offset 0)

| Offset | Size | Type | Field | Value |
|---|---|---|---|---|
| 0 | 4 | `uint32` | `header_size` | 16 |
| 4 | 4 | `uint32` | `word_count` | number of words in the dictionary |
| 8 | 4 | `uint32` | `cell_count` | number of cells that follow |
| 12 | 4 | `uint32` | `cell_size` | 24 |

### Cell (24 bytes each, from offset `header_size`)

| Offset in cell | Size | Type | Field | Meaning |
|---|---|---|---|---|
| 0 | 4 | `int32` | `child` | index of the first child cell, `-1` if none |
| 4 | 4 | `int32` | `sibling` | index of the next cell in the same list, `-1` if none |
| 8 | 8 | `double` (IEEE 754) | `weight` | word weight, only meaningful on a terminator cell, `0.0` on letter cells |
| 16 | 1 | `uint8` | `elem` | the letter `'A'`..`'Z'` (uppercase), or `0` for a word terminator |
| 17 | 7 | | padding | zero bytes |

Cell `i` starts at `header_size + i * cell_size`. The reader must use the `header_size` and `cell_size` stored in the file to find the cells, not the constants 16 and 24.

## What the cells mean

- Cell `0` is the first cell of the list of first letters (the roots). An empty dictionary has `cell_count = 0` and the file is just the 16 byte header.
- A **list** is a cell and all the cells reached by following `sibling`. All the cells of a list are the alternatives at the same position of a word.
- A letter cell's `child` is the list of what can follow that letter. A word ends with a **terminator** cell (`elem = 0`, `child = -1`) in the list that follows its last letter. The terminator carries the word's `weight`.
- A word is present if, going letter by letter from cell `0`, each letter is found in the current list, and the list after the last letter contains a terminator. If the list after the last letter has no terminator but is not empty, the string is only a prefix.
- Cells are numbered in prefix (depth-first) order: a cell always comes before its children and before its next siblings, so `child` and `sibling` are always **greater than the cell's own index**. `-1` is the only value smaller than that.
- Siblings are in insertion order (the order of the words in the source `.txt`); the order is not sorted and a terminator can be anywhere in its list. Readers must not rely on an order.
- Weights come from the `.txt` file (second token on a line, default `1.0`). A word listed twice is stored once, with the last weight.

## What the reader checks

The engine never reads the whole tree at once (teacher's request): `bgl_dict_open` reads only the header, and each cell is read when a lookup or the solver needs it (`fseek` + `fread` in `BGL_DICT_ON_DISK`, from an array loaded once in `BGL_DICT_IN_MEMORY`). So the checks are split in two.

When opening (`bgl_lex_read_header`), the file is refused (`bgl_dict_open` returns `NULL`, the apps exit 255) if any of these is false:

- the file is at least 16 bytes, `header_size` is 16 and `cell_size` is 24;
- `cell_count` fits in an `int32` (cell indices are `int32`);
- the file size is exactly `header_size + cell_count * cell_size`.

When a cell is read (`bgl_lex_cell_valid`), the lookup returns `BGL_LOOKUP_ERROR` (the apps exit 255) if any of these is false:

- the index is below `cell_count`;
- `sibling` is `-1` or a valid index greater than the cell's own index;
- `elem` is `'A'`..`'Z'` or `0`; a terminator (`0`) has `child = -1`; a letter has a `child` that is a valid index greater than its own.

Since every link points forward, a walk can never loop. A corrupted cell is only found if it is read, so a lookup that never reaches it still works, and `solve` can print some words before it stops on it. `word_count` is not checked (that would mean reading every cell).

A file written on a platform where the structs have another size (for example 32-bit x86 Linux, where a `double` is aligned on 4 bytes and the cell is 20 bytes) is refused by the size checks rather than misread.

## Example

`dico.txt`:

```
OU 2.5
OUI 1.5
VIE 1
```

`dictionnary_build dico.txt dico.lex` gives a 232 byte file (`16 + 9 * 24`). Header:

```
10 00 00 00   header_size = 16
03 00 00 00   word_count  = 3
09 00 00 00   cell_count  = 9
18 00 00 00   cell_size   = 24
```

The 9 cells (`-1` is `ff ff ff ff` in the file):

| Cell | `elem` | `child` | `sibling` | `weight` | Role |
|---|---|---|---|---|---|
| 0 | `O` | 1 | 5 | 0 | first letter of `OU` / `OUI`; sibling is `V` |
| 1 | `U` | 2 | -1 | 0 | |
| 2 | `\0` | -1 | 3 | 2.5 | end of `OU`; sibling is `I` |
| 3 | `I` | 4 | -1 | 0 | |
| 4 | `\0` | -1 | -1 | 1.5 | end of `OUI` |
| 5 | `V` | 6 | -1 | 0 | |
| 6 | `I` | 7 | -1 | 0 | |
| 7 | `E` | 8 | -1 | 0 | |
| 8 | `\0` | -1 | -1 | 1.0 | end of `VIE` |

The bytes of cell 0 (offset 16) and cell 2 (offset 64):

```
cell 0: 01 00 00 00  05 00 00 00  00 00 00 00 00 00 00 00  4f 00 00 00 00 00 00 00
        child=1      sibling=5    weight=0.0               'O' + 7 bytes of padding

cell 2: ff ff ff ff  03 00 00 00  00 00 00 00 00 00 04 40  00 00 00 00 00 00 00 00
        child=-1     sibling=3    weight=2.5               elem=0 (terminator) + padding
```

Looking up `OUI`: list at 0 has `O` (cell 0) -> its child list starts at 1 and has `U` -> list at 2 has the terminator (cell 2, word `OU`), then `I` (cell 3) -> list at 4 has a terminator (cell 4): the word is present, weight `1.5`. `OU` is present too (cell 2); `OUIX` fails at the list of cell 4, `VI` is a prefix (list at 7 is not empty but has no terminator).

## Notes for another reader or writer

- Read the header first and check `header_size` and `cell_size` before using the cells. Use little-endian reads for the integers and for the `double` (Java: `ByteBuffer.order(ByteOrder.LITTLE_ENDIAN)`; PHP: the `V` code for 32-bit values and `e` for the double, converting `V` to signed for `child` / `sibling`).
- A writer that wants the C engine to accept its files must: use `header_size = 16`, `cell_size = 24`, zero the padding, number the cells in prefix order, store uppercase letters only, put the weight on the terminator only, and set `word_count` to the number of terminators.
- The professor's TP format only needs the header's first four fields and the cell fields `elem`, `child` (`fils`) and `sibling` (`frere`); the weight is our extra field, as the subject allows.
