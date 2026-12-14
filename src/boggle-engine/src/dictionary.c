#include <boggle/dictionary.h>
#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <boggle/alloc.h>
#include <boggle/file_parser.h>
#include <boggle/log.h>
#include "dictionary_cells.h"
#include "lex.h"
#include "trie.h"

typedef struct BglDictionary {
    BglLexHeader header;
    BglDictMode mode;
    FILE* file; // for BGL_DICT_ON_DISK
    BglLexCell* cells; // for BGL_DICT_IN_MEMORY
} BglDictionary;

static void on_word_parsed_into_trie(const char* token, size_t tokenLen, double weight, void* userData);

// memory mode, load cells from file handle this->file
static bool dict_load_cells(BglDictionary* this);

static bool dict_read_cell(const BglDictionary* this, int32_t idx, BglLexCell* out_cell);


bool bgl_dict_build(const char* txtPath, const char* lexPath) {
    if (!txtPath || !lexPath) {
        BGL_LOG_E("txt and lex paths can't be NULL");
        return false;
    }

    BglTrie trie;
    bgl_trie_create(&trie);

    bool ok = bgl_file_parser_parse_file(txtPath, on_word_parsed_into_trie, &trie);
    if (!ok) {
        goto cleanup;
    }

    ok = bgl_lex_save(&trie, lexPath);

cleanup:
    bgl_trie_destroy(&trie);
    return ok;
}

BglDictionary* bgl_dict_open(const char* lexPath, BglDictMode mode) {
    if (!lexPath) {
        BGL_LOG_E("lex path can't be NULL");
        return NULL;
    }

    BglDictionary* dict = (BglDictionary*)BGL_CALLOC(1, sizeof(BglDictionary));
    if (!dict) {
        BGL_LOG_E("failed to allocate bgl dictionary");
        return NULL;
    }
    dict->mode = mode;

    dict->file = fopen(lexPath, "rb");
    if (!dict->file) {
        BGL_LOG_E("failed to open '%s'", lexPath);
        goto fail;
    }

    if (!bgl_lex_read_header(dict->file, &dict->header)) {
        BGL_LOG_E("'%s' is not a valid .lex file", lexPath);
        goto fail;
    }

    if (mode == BGL_DICT_IN_MEMORY && !dict_load_cells(dict)) {
        goto fail;
    }

    BGL_LOG_T("opened bgl dictionary");
    return dict;

fail:
    bgl_dict_close(dict);
    return NULL;
}

void bgl_dict_close(BglDictionary* this) {
    assert(this);
    if (this->file) {
        fclose(this->file);
    }
    BGL_FREE(this->cells);
    BGL_FREE(this);

    BGL_LOG_T("closed bgl dictionary");
}

BglLookup bgl_dict_lookup_cstr(const BglDictionary* this, const char* word, double* out_weight) {
    return bgl_dict_lookup_str(this, word, word ? strlen(word) : 0, out_weight);
}

BglLookup bgl_dict_lookup_str(const BglDictionary* this, const char* word, size_t len, double* out_weight) {
    assert(this);
    if (out_weight) {
        *out_weight = 0.0;
    }

    if (!word || len == 0) {
        return BGL_LOOKUP_ABSENT;
    }

    // follow letters
    int32_t list = bgl_dict_first_list(this);
    for (size_t i = 0; i < len; i++) {
        const char letter = (char)toupper((unsigned char)word[i]);
        if (letter == '\0') {
            return BGL_LOOKUP_ABSENT;
        }

        int32_t idx;
        BglLexCell cell;
        if (!bgl_dict_find_in_list(this, list, letter, &idx, &cell)) {
            return BGL_LOOKUP_ERROR;
        }
        if (idx == BGL_LEX_NONE) {
            return BGL_LOOKUP_ABSENT;
        }

        list = cell.child;
    }

    // list after last letter is a word if it has \0 otherwise its a prefix
    int32_t endIdx;
    BglLexCell end;
    if (!bgl_dict_find_in_list(this, list, '\0', &endIdx, &end)) {
        return BGL_LOOKUP_ERROR;
    }
    if (endIdx == BGL_LEX_NONE) {
        return BGL_LOOKUP_PREFIX;
    }

    if (out_weight) {
        *out_weight = end.weight;
    }
    return BGL_LOOKUP_WORD;
}

int32_t bgl_dict_first_list(const BglDictionary* this) {
    return this->header.cell_count > 0 ? 0 : BGL_LEX_NONE;
}

bool bgl_dict_find_in_list(const BglDictionary* this, int32_t head, char letter, int32_t* out_idx, BglLexCell* out_cell) {
    int32_t idx = head;
    while (idx != BGL_LEX_NONE) {
        if (!dict_read_cell(this, idx, out_cell)) {
            return false;
        }

        if (out_cell->elem == letter) {
            break;
        }

        idx = out_cell->sibling;
    }

    *out_idx = idx;
    return true;
}


static void on_word_parsed_into_trie(const char* token, size_t tokenLen, double weight, void* userData) {
    BglTrie* trie = (BglTrie*)userData;
    bgl_trie_insert_str(trie, token, tokenLen, weight);
}

static bool dict_load_cells(BglDictionary* this) {
    const size_t count = this->header.cell_count;
    if (count > 0) {
        this->cells = (BglLexCell*)BGL_MALLOC(count * sizeof(BglLexCell));
        if (!this->cells) {
            BGL_LOG_E("failed to allocate %lu lex cells", (unsigned long)count);
            return false;
        }

        // cells start after header, file cursor should be at start of cells
        if (fread(this->cells, sizeof(BglLexCell), count, this->file) != count) {
            BGL_LOG_E("failed to read the lex cells");
            return false;
        }
    }

    fclose(this->file);
    this->file = NULL;
    return true;
}

static bool dict_read_cell(const BglDictionary* this, int32_t idx, BglLexCell* out_cell) {
    if (idx < 0 || (uint32_t)idx >= this->header.cell_count) {
        BGL_LOG_E("lex cell index %ld out of range", (long)idx);
        return false;
    }

    if (this->mode == BGL_DICT_IN_MEMORY) {
        *out_cell = this->cells[idx];
    }
    else {
        const long offset = (long)this->header.header_size + (long)idx * (long)this->header.cell_size;
        if (fseek(this->file, offset, SEEK_SET) != 0 || fread(out_cell, sizeof(BglLexCell), 1, this->file) != 1) {
            BGL_LOG_E("failed to read lex cell %ld", (long)idx);
            return false;
        }
    }

    if (!bgl_lex_cell_valid(&this->header, idx, out_cell)) {
        BGL_LOG_E("lex cell %ld is corrupted", (long)idx);
        return false;
    }

    return true;
}
