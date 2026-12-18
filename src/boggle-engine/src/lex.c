#include "lex.h"
#include <stdint.h>
#include <string.h>

#include <boggle/alloc.h>
#include <boggle/io.h>
#include <boggle/log.h>
#include <boggle/vector.h>

#define LEX_CELL_VECTOR_INITIAL_CAPACITY 1024

// appends the cells of a sibling list and its subtrees (prefix order), outFirst receives the index of the first one
static bool lex_extract_list(const BglTrieNode* head, BglVector* cells, int32_t* outFirst);

// links point forward (prefix order)
static bool lex_link_valid(const BglLexHeader* header, int32_t idx, int32_t link);

bool bgl_lex_save(const BglTrie* trie, const char* path) {
    if (!trie || !path) {
        BGL_LOG_E("trie and path can't be NULL");
        return false;
    }

    BglVector cells = bgl_vec_create(sizeof(BglLexCell), LEX_CELL_VECTOR_INITIAL_CAPACITY);
    if (!bgl_vec_valid(&cells)) {
        BGL_LOG_E("failed to create cell vector");
        return false;
    }

    int32_t first;
    if (!lex_extract_list(trie->root, &cells, &first)) {
        bgl_vec_destroy(&cells);
        return false;
    }

    BglLexHeader header;
    memset(&header, 0, sizeof(header));
    header.header_size = (uint32_t)sizeof(BglLexHeader);
    header.word_count = (uint32_t)trie->word_count;
    header.cell_count = (uint32_t)cells.size;
    header.cell_size = (uint32_t)sizeof(BglLexCell);

    size_t cellsBytes = cells.size * sizeof(BglLexCell);
    size_t total = sizeof(BglLexHeader) + cellsBytes;
    uint8_t* buffer = (uint8_t*)BGL_CALLOC(1, total); // zeroed memory
    if (!buffer) {
        BGL_LOG_E("failed to allocate %lu bytes", (unsigned long)total);
        bgl_vec_destroy(&cells);
        return false;
    }

    memcpy(buffer, &header, sizeof(header));
    if (cellsBytes > 0) {
        memcpy(buffer + sizeof(header), cells.items, cellsBytes);
    }

    bool ok = bgl_write_file(path, buffer, total);

    BGL_FREE(buffer);
    bgl_vec_destroy(&cells);
    return ok;
}

bool bgl_lex_read_header(FILE* file, BglLexHeader* out_header) {
    if (!file || !out_header) {
        BGL_LOG_E("file and header can't be NULL");
        return false;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        BGL_LOG_E("failed to seek in lex file");
        return false;
    }

    const long size = ftell(file);
    if (size < 0 || fseek(file, 0, SEEK_SET) != 0) {
        BGL_LOG_E("failed to get the size of the lex file");
        return false;
    }

    if ((unsigned long)size < sizeof(BglLexHeader) || fread(out_header, sizeof(BglLexHeader), 1, file) != 1) {
        BGL_LOG_E("lex file is too small to contain a header");
        return false;
    }

    if (out_header->header_size != sizeof(BglLexHeader) || out_header->cell_size != sizeof(BglLexCell)) {
        BGL_LOG_E("incompatible lex header layout");
        return false;
    }

    // cell indices are int32_t
    if (out_header->cell_count > INT32_MAX) {
        BGL_LOG_E("too many cells in lex file");
        return false;
    }

    const uint64_t expected = (uint64_t)out_header->header_size + (uint64_t)out_header->cell_count * out_header->cell_size;
    if ((uint64_t)size != expected) {
        BGL_LOG_E("lex file size doesn't match its cell count");
        return false;
    }

    return true;
}

bool bgl_lex_cell_valid(const BglLexHeader* header, int32_t idx, const BglLexCell* cell) {
    if (cell->sibling != BGL_LEX_NONE && !lex_link_valid(header, idx, cell->sibling)) {
        return false;
    }

    if (cell->elem == '\0') {
        return cell->child == BGL_LEX_NONE; // word terminator has no child
    }

    if (cell->elem < 'A' || cell->elem > 'Z') {
        return false;
    }

    // a letter is always followed by at least a terminator
    return lex_link_valid(header, idx, cell->child);
}

static bool lex_extract_list(const BglTrieNode* head, BglVector* cells, int32_t* outFirst) {
    int32_t prev = BGL_LEX_NONE;
    *outFirst = BGL_LEX_NONE;

    for (const BglTrieNode* node = head; node; node = node->next) {
        if (cells->size >= INT32_MAX) {
            BGL_LOG_E("too many cells");
            return false;
        }
        int32_t currentCellIdx = (int32_t)cells->size;

        BglLexCell cell;
        memset(&cell, 0, sizeof(cell));
        cell.child = BGL_LEX_NONE;
        cell.sibling = BGL_LEX_NONE;
        cell.weight = node->weight;
        cell.elem = node->letter;

        bgl_vec_push_back(cells, &cell);
        if (cells->size != (size_t)currentCellIdx + 1) {
            BGL_LOG_E("failed to add a cell");
            return false;
        }

        // cells are accessed by index bcs vector can be reallocated
        if (prev == BGL_LEX_NONE) {
            *outFirst = currentCellIdx;
        }
        else {
            BglLexCell* prevCell = (BglLexCell*)bgl_vec_at(cells, (size_t)prev);
            prevCell->sibling = currentCellIdx;
        }

        int32_t child;
        if (!lex_extract_list(node->child, cells, &child)) {
            return false;
        }

        BglLexCell* currentCell = (BglLexCell*)bgl_vec_at(cells, (size_t)currentCellIdx);
        currentCell->child = child;

        prev = currentCellIdx;
    }

    return true;
}

static bool lex_link_valid(const BglLexHeader* header, int32_t idx, int32_t link) {
    return link > idx && (uint32_t)link < header->cell_count;
}
