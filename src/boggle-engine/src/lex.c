#include "lex.h"
#include <stdint.h>
#include <string.h>

#include <boggle/alloc.h>
#include <boggle/io.h>
#include <boggle/log.h>
#include <boggle/vector.h>

#define LEX_CELL_VECTOR_INITIAL_CAPACITY 1024
#define LEX_MAX_WORD_LENGTH 256

typedef struct {
    const uint8_t* cells; // start of the cell array inside the file buffer
    uint32_t cellCount;
    uint32_t visited;
    uint32_t wordCount;
    BglTrie* trie;
    char word[LEX_MAX_WORD_LENGTH];
} LexReader;

// appends the cells of a sibling list and its subtrees (prefix order), outFirst receives the index of the first one
static bool lex_extract_list(const BglTrieNode* head, BglVector* cells, int32_t* outFirst);

static bool lex_parse(BglTrie* trie, const uint8_t* data, size_t size);

static BglLexCell lex_read_cell(const LexReader* reader, int32_t idx);

static bool lex_read_list(LexReader* reader, int32_t head, size_t depth);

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

bool bgl_lex_load(BglTrie* trie, const char* path) {
    if (!trie || !path) {
        BGL_LOG_E("trie and path can't be NULL");
        return false;
    }

    uint8_t* data = NULL;
    size_t size = 0;
    if (!bgl_read_file(path, (char**)&data, &size)) {
        return false;
    }

    bool ok = lex_parse(trie, data, size);
    BGL_FREE(data);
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

static bool lex_parse(BglTrie* trie, const uint8_t* data, size_t size) {
    if (size < sizeof(BglLexHeader)) {
        BGL_LOG_E("lex file is too small to contain a header");
        return false;
    }

    BglLexHeader header;
    memcpy(&header, data, sizeof(header));

    if (header.header_size != sizeof(BglLexHeader) || header.cell_size != sizeof(BglLexCell)) {
        BGL_LOG_E("incompatible lex header layout");
        return false;
    }

    size_t payload = size - header.header_size;
    if (payload % header.cell_size != 0 || payload / header.cell_size != header.cell_count) {
        BGL_LOG_E("lex file size doesn't match its cell count");
        return false;
    }

    LexReader* reader = (LexReader*)BGL_MALLOC(sizeof(LexReader));
    if (!reader) {
        BGL_LOG_E("failed to allocate lex reader");
        return false;
    }
    memset(reader, 0, sizeof(*reader));
    reader->cells = data + header.header_size;
    reader->cellCount = header.cell_count;
    reader->trie = trie;

    int head = header.cell_count > 0 ? 0 : BGL_LEX_NONE;
    bool ok = lex_read_list(reader, head, 0);
    if (ok && (reader->wordCount != header.word_count || trie->word_count != header.word_count)) {
        BGL_LOG_E("lex word count doesn't match its content");
        ok = false;
    }

    BGL_FREE(reader);
    return ok;
}

static BglLexCell lex_read_cell(const LexReader* reader, int32_t idx) {
    BglLexCell cell;
    memcpy(&cell, reader->cells + (size_t)idx * sizeof(BglLexCell), sizeof(cell));
    return cell;
}

static bool lex_read_list(LexReader* reader, int32_t head, size_t depth) {
    int32_t idx = head;

    while (idx != BGL_LEX_NONE) {
        if (idx < 0 || (uint32_t)idx >= reader->cellCount || reader->visited >= reader->cellCount) {
            BGL_LOG_E("invalid cell index in lex file");
            return false;
        }
        reader->visited++;

        BglLexCell cell = lex_read_cell(reader, idx);
        if (cell.sibling != BGL_LEX_NONE && cell.sibling <= idx) {
            BGL_LOG_E("invalid sibling in lex file");
            return false;
        }

        if (cell.elem == '\0') {
            if (depth == 0 || cell.child != BGL_LEX_NONE) {
                BGL_LOG_E("invalid word terminator in lex file");
                return false;
            }

            bgl_trie_insert_str(reader->trie, reader->word, depth, cell.weight);
            reader->wordCount++;
        }
        else {
            if (cell.elem < 'A' || cell.elem > 'Z' || depth >= LEX_MAX_WORD_LENGTH) {
                BGL_LOG_E("invalid letter in lex file");
                return false;
            }
            if (cell.child == BGL_LEX_NONE || cell.child <= idx) {
                BGL_LOG_E("invalid child in lex file");
                return false;
            }

            reader->word[depth] = cell.elem;
            if (!lex_read_list(reader, cell.child, depth + 1)) {
                return false;
            }
        }

        idx = cell.sibling;
    }

    return true;
}

static bool lex_link_valid(const BglLexHeader* header, int32_t idx, int32_t link) {
    return link > idx && (uint32_t)link < header->cell_count;
}
