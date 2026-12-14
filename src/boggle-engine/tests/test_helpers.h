#ifndef BGL_TEST_HELPERS_H
#define BGL_TEST_HELPERS_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <boggle/alloc.h>
#include <boggle/dictionary.h>
#include <boggle/io.h>
#include "../src/trie.h"

// changes one cell of a .lex, idx is the index of that cell
typedef void (*CorruptCellFn)(BglLexCell* cell, int32_t idx);

// builds the .txt fixture into a .lex in the working directory (one per fixture) and opens it
static inline BglDictionary* open_fixture_mode(const char* name, BglDictMode mode) {
    char txtPath[512];
    char lexPath[256];
    snprintf(txtPath, sizeof(txtPath), "%s/%s", BGL_TEST_FIXTURES_DIR, name);
    snprintf(lexPath, sizeof(lexPath), "%s.lex", name);

    if (!bgl_dict_build(txtPath, lexPath)) {
        return NULL;
    }

    return bgl_dict_open(lexPath, mode);
}

// the apps read the dictionary from disk, so the tests do too by default
static inline BglDictionary* open_fixture(const char* name) {
    return open_fixture_mode(name, BGL_DICT_ON_DISK);
}

// builds the .txt fixture into lexPath, then corrupts the first cell that holds letter
// the header stays valid, so the file still opens and the error only shows up when that cell is read
static inline bool write_corrupted_fixture(
    const char* name,
    const char* lexPath,
    char letter,
    CorruptCellFn corrupt
)
{
    char txtPath[512];
    snprintf(txtPath, sizeof(txtPath), "%s/%s", BGL_TEST_FIXTURES_DIR, name);
    if (!bgl_dict_build(txtPath, lexPath)) {
        return false;
    }

    char* data = NULL;
    size_t size = 0;
    if (!bgl_read_file(lexPath, &data, &size)) {
        return false;
    }

    bool ok = false;
    BglLexCell* cells = (BglLexCell*)(data + sizeof(BglLexHeader));
    const size_t count = (size - sizeof(BglLexHeader)) / sizeof(BglLexCell);

    size_t idx = 0;
    while (idx < count && cells[idx].elem != letter) {
        idx++;
    }
    if (idx == count) {
        goto cleanup;
    }

    corrupt(&cells[idx], (int32_t)idx);
    ok = bgl_write_file(lexPath, data, size);

cleanup:
    BGL_FREE(data);
    return ok;
}

// corruptions found by bgl_lex_cell_valid

static inline void corrupt_letter(BglLexCell* cell, int32_t idx) {
    (void)idx;
    cell->elem = 'a';
}

static inline void corrupt_child_out_of_range(BglLexCell* cell, int32_t idx) {
    (void)idx;
    cell->child = 1000;
}

static inline void corrupt_sibling_loop(BglLexCell* cell, int32_t idx) {
    cell->sibling = idx;
}

#endif /* BGL_TEST_HELPERS_H */
