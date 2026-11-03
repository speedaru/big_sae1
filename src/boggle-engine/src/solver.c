#include <boggle/solver.h>
#include <string.h>

#include <boggle/alloc.h>
#include <boggle/log.h>
#include "trie.h"
#include <boggle/validator.h>

#define WORD_LIST_INITIAL_CAPACITY 16

// grid/wordList never change so they're bundled here
typedef struct {
    const BglGrid* grid;
    BglVector* wordList;
} BglSolveContext;

static void found_word_add_cell(BglFoundWord* word, BglPos pos, const BglLetter* cell);

static bool path_contains_pos(const BglPath* path, BglPos pos);

/**
 * @brief tries to use the cell at pos (1 or 2 letters) as the next letters following node.
 * on success, fills outPrefix with prefix extended by pos's cell, pushes
 * the completed word to ctx->wordList if it's a full word, and returns the
 * trie node reached.
 * @return the trie node reached, or NULL if pos's letters aren't a valid next
 * step from node (outPrefix is left untouched in that case)
 */
static const BglTrieNode* try_consume_cell(const BglSolveContext* ctx, BglPos pos, const BglTrieNode* node, const BglFoundWord* prefix, BglFoundWord* outPrefix);

static void solve_words(const BglSolveContext* ctx, BglPos pos, const BglTrieNode* node, const BglFoundWord* prefix);


BglVector bgl_solve(const BglGrid* grid, const BglDictionary* dict) {
    BglVector wordList = bgl_vec_create(sizeof(BglFoundWord), WORD_LIST_INITIAL_CAPACITY);
    if (!bgl_vec_valid(&wordList)) {
        BGL_LOG_E("failed to create wordlist");
        return wordList;
    }

    const BglTrie* trie = bgl_dict_get_trie(dict);
    BglSolveContext ctx = { .grid = grid, .wordList = &wordList };

    // iterate over the grid, each cell as a potential starting letter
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
    // word is zero initialized so strcat keeps it null terminated
    strcat(word->word, cell->letters);
    word->path.positions[word->path.length] = pos;
    word->path.length++;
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

    // walk the trie one letter at a time, every letter of the cell must form a valid prefix
    const BglTrieNode* child = node;
    for (const char* it = cell->letters; *it; it++) {
        int letterIdx = bgl_trie_calc_letter_idx(*it);
        if (letterIdx < 0) {
            // not a letter
            return NULL;
        }

        child = child->children[letterIdx];
        if (!child) {
            // letters don't form a valid prefix
            return NULL;
        }
    }

    // cell forms a valid prefix so make a copy of previous prefix and add current cell
    memcpy(outPrefix, prefix, sizeof(BglFoundWord));
    found_word_add_cell(outPrefix, pos, cell);

    // check if current cell forms a word
    if (child->is_word) {
        // add current word to word list since it's a complete word
        bgl_vec_push_back(ctx->wordList, outPrefix);
        BglFoundWord* slot = bgl_vec_back(ctx->wordList);
        if (!slot) {
            BGL_LOG_E("failed to push back word in word list");
        } else {
            slot->weight = child->weight;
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

    // get neighbors
    BglPos neighbors[BGL_GRID_NEIGHBOR_COUNT];
    memset(neighbors, 0, sizeof(neighbors));

    const int neighborCount = bgl_grid_neighbors(ctx->grid, pos, neighbors);
    if (neighborCount <= 0) {
        // no neighbors
        return;
    }

    // recurse into every neighbor that isn't already part of this path
    for (const BglPos* it = neighbors; it < neighbors + neighborCount; it++) {
        if (path_contains_pos(&extendedPrefix.path, *it)) {
            // skip cells that are already in path
            continue;
        }

        solve_words(ctx, *it, child, &extendedPrefix);
    }
}
