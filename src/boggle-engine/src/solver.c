#include <boggle/solver.h>
#include <string.h>
#include <ctype.h>

#include <boggle/alloc.h>
#include <boggle/log.h>
#include "trie.h"
#include <boggle/validator.h>

#define WORD_LIST_INITIAL_CAPACITY 16

typedef struct {
    const BglGrid* grid;
    BglVector* wordList;
    size_t minLength;
} BglSolveContext;

static void found_word_add_cell(BglFoundWord* word, BglPos pos, const BglLetter* cell);

static bool path_contains_pos(const BglPath* path, BglPos pos);

static bool word_list_contains(const BglVector* wordList, const char* word);

/**
 * @brief tries to use the cell at pos as the next letters
 * on success, fills outPrefix with prefix extended by pos's cell, pushes
 * the completed word to ctx->wordList if it's a full word, and returns the
 * trie node reached.
 * @return the trie node reached, or NULL if pos's letter isn't a valid prefix (outPrefix untouched)
 */
static const BglTrieNode* try_consume_cell(const BglSolveContext* ctx, BglPos pos, const BglTrieNode* node, const BglFoundWord* prefix, BglFoundWord* outPrefix);

static void solve_words(const BglSolveContext* ctx, BglPos pos, const BglTrieNode* node, const BglFoundWord* prefix);


BglVector bgl_solve(const BglGrid* grid, const BglDictionary* dict, size_t min_length) {
    BglVector wordList = bgl_vec_create(sizeof(BglFoundWord), WORD_LIST_INITIAL_CAPACITY);
    if (!bgl_vec_valid(&wordList)) {
        BGL_LOG_E("failed to create wordlist");
        return wordList;
    }

    const BglTrie* trie = bgl_dict_get_trie(dict);
    BglSolveContext ctx = { .grid = grid, .wordList = &wordList, .minLength = min_length };

    // iterate over the grid and check if each cell for a word
    for (int row = 0; row < grid->rows; row++) {
        for (int col = 0; col < grid->cols; col++) {
            BglPos pos = { row, col };
            BglFoundWord emptyPrefix;
            memset(&emptyPrefix, 0, sizeof(BglFoundWord));

            solve_words(&ctx, pos, trie->root, &emptyPrefix);
        }
    }

    return wordList;
}


static void found_word_add_cell(BglFoundWord* word, BglPos pos, const BglLetter* cell) {
    strcat(word->word, cell->letters);
    word->path.positions[word->path.length] = pos;
    word->path.length++;
}

static bool word_list_contains(const BglVector* wordList, const char* word) {
    for (const BglFoundWord* it = bgl_vec_begin(wordList); it < (const BglFoundWord*)bgl_vec_end(wordList); it++) {
        if (strcmp(it->word, word) == 0) {
            return true;
        }
    }
    return false;
}

static bool path_contains_pos(const BglPath* path, BglPos pos) {
    for (size_t i = 0; i < path->length; i++) {
        if (path->positions[i].row == pos.row && path->positions[i].col == pos.col) {
            return true;
        }
    }
    return false;
}

static const BglTrieNode* try_consume_cell(const BglSolveContext* ctx, BglPos pos, const BglTrieNode* node, const BglFoundWord* prefix, BglFoundWord* outPrefix) {
    const BglLetter* cell = bgl_grid_at(ctx->grid, pos.row, pos.col);
    if (!cell || prefix->path.length >= BGL_PATH_MAX_LENGTH) {
        return NULL;
    }

    // get trie node for letter in cell pos
    const BglTrieNode* child = NULL;
    const BglTrieNode* list = node;
    for (const char* it = cell->letters; *it; it++) {
        child = bgl_trie_find_sibling(list, (char)toupper((unsigned char)*it));
        if (!child) {
            // letters don't form a valid prefix
            return NULL;
        }
        list = child->child;
    }

    if (!child) {
        // cell has no letters
        return NULL;
    }

    // cell forms a valid prefix so make a copy of previous prefix and add current cell
    memcpy(outPrefix, prefix, sizeof(BglFoundWord));
    found_word_add_cell(outPrefix, pos, cell);

    // check if current cell forms a word
    const BglTrieNode* terminator = bgl_trie_terminator(child);
    // a word can be spelled by several paths, only keep the first one
    if (terminator && strlen(outPrefix->word) >= ctx->minLength && !word_list_contains(ctx->wordList, outPrefix->word)) {
        // add current word to word list
        bgl_vec_push_back(ctx->wordList, outPrefix);
        BglFoundWord* slot = bgl_vec_back(ctx->wordList);
        if (!slot) {
            BGL_LOG_E("failed to push back word in word list");
        } else {
            slot->weight = terminator->weight;
        }
    }

    return child;
}

static void solve_words(const BglSolveContext* ctx, BglPos pos, const BglTrieNode* node, const BglFoundWord* prefix) {
    BglFoundWord extendedPrefix;
    const BglTrieNode* child = try_consume_cell(ctx, pos, node, prefix, &extendedPrefix);
    if (!child) {
        return;
    }

    BglPos neighbors[BGL_GRID_NEIGHBOR_COUNT];
    memset(neighbors, 0, sizeof(neighbors));

    const int neighborCount = bgl_grid_neighbors(ctx->grid, pos, neighbors);
    if (neighborCount <= 0) {
        return;
    }

    // recurse into every neighbor
    for (const BglPos* it = neighbors; it < neighbors + neighborCount; it++) {
        if (path_contains_pos(&extendedPrefix.path, *it)) {
            // skip cells that are already in path
            continue;
        }

        solve_words(ctx, *it, child->child, &extendedPrefix);
    }
}
