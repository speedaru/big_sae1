#include <boggle/solver.h>
#include <string.h>

#include <boggle/alloc.h>
#include <boggle/log.h>
#include "trie.h"

#define WORD_LIST_INITIAL_CAPACITY 16
#define SEEN_LIST_INITIAL_CAPACITY 16

typedef struct {
    const BglGrid* grid;
    size_t minLength;
    BglSolveCallback callback;
    void* userData;

    BglFoundWord currentPrefix; // shared between recursive calls
    size_t wordLength;
    bool* visited; // a cell is visited if its in currentPrefix.path

    BglVector seen; // dedup already found words, vector of BglTrieNode*
    bool failed;
} BglSolveContext;

typedef struct {
    BglVector* wordList;
    bool failed;
} BglCollectCtx;

/**
 * @brief walks the trie letters of cell, returns the node reached or NULL if they're not a prefix
 * outLetterCount receives the number of letters of the cell
 */
static const BglTrieNode* trie_follow_cell(const BglTrieNode* node, const BglLetter* cell, size_t* outLetterCount);

// returns false if the search must stop
static bool report_word(BglSolveContext* ctx, const BglTrieNode* node);

// returns false if the search must stop
static bool solve_from(BglSolveContext* ctx, BglPos pos, const BglTrieNode* node);

static bool collect_word(const BglFoundWord* word, void* userData);


bool bgl_solve_for_each(const BglGrid* grid, const BglDictionary* dict, size_t min_length, BglSolveCallback callback, void* userData) {
    if (!grid || !dict || !callback) {
        BGL_LOG_E("invalid solver arguments");
        return false;
    }

    if (grid->rows <= 0 || grid->cols <= 0) {
        return true; // nothing to solve
    }

    BglSolveContext ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.grid = grid;
    ctx.minLength = min_length;
    ctx.callback = callback;
    ctx.userData = userData;

    // initialize lists
    ctx.visited = BGL_CALLOC((size_t)grid->rows * (size_t)grid->cols, sizeof(bool));
    ctx.seen = bgl_vec_create(sizeof(const BglTrieNode*), SEEN_LIST_INITIAL_CAPACITY);
    if (!ctx.visited || !bgl_vec_valid(&ctx.seen)) {
        BGL_LOG_E("failed to allocate solver state");
        BGL_FREE(ctx.visited);
        if (bgl_vec_valid(&ctx.seen)) {
            bgl_vec_destroy(&ctx.seen);
        }
        return false;
    }

    const BglTrie* trie = bgl_dict_get_trie(dict);

    // start a word from every cell of the grid
    for (int row = 0; row < grid->rows; row++) {
        for (int col = 0; col < grid->cols; col++) {
            BglPos pos = { row, col };
            if (!solve_from(&ctx, pos, trie->root)) {
                goto done;
            }
        }
    }

done:
    BGL_FREE(ctx.visited);
    bgl_vec_destroy(&ctx.seen);
    return !ctx.failed;
}

BglVector bgl_solve(const BglGrid* grid, const BglDictionary* dict, size_t min_length) {
    BglVector wordList = bgl_vec_create(sizeof(BglFoundWord), WORD_LIST_INITIAL_CAPACITY);
    if (!bgl_vec_valid(&wordList)) {
        BGL_LOG_E("failed to create wordlist");
        return wordList;
    }

    BglCollectCtx collect = { .wordList = &wordList, .failed = false };
    bool ok = bgl_solve_for_each(grid, dict, min_length, collect_word, &collect);
    if (!ok || collect.failed) {
        BGL_LOG_E("solving failed");
        bgl_vec_destroy(&wordList);
        return wordList;
    }

    return wordList;
}


static const BglTrieNode* trie_follow_cell(const BglTrieNode* node, const BglLetter* cell, size_t* outLetterCount) {
    const BglTrieNode* child = NULL;
    size_t count = 0;

    for (const char* it = cell->letters; *it; it++) {
        child = bgl_trie_find_sibling(node, *it);
        if (!child) {
            return NULL;
        }
        node = child->child;
        count++;
    }

    *outLetterCount = count;
    return child;
}

static bool report_word(BglSolveContext* ctx, const BglTrieNode* node) {
    const BglTrieNode* terminator = bgl_trie_terminator(node);
    if (!terminator || ctx->wordLength < ctx->minLength) {
        return true;
    }

    // dedup, dont report words that were already reported
    if (bgl_vec_find(&ctx->seen, &terminator, bgl_vec_cmp_bytes)) {
        return true;
    }

    // remember visited word
    if (!bgl_vec_push_back(&ctx->seen, &terminator)) {
        BGL_LOG_E("failed to remember found word");
        ctx->failed = true;
        return false;
    }

    ctx->currentPrefix.weight = terminator->weight;
    return ctx->callback(&ctx->currentPrefix, ctx->userData);
}

static bool solve_from(BglSolveContext* ctx, BglPos pos, const BglTrieNode* node) {
    const BglLetter* cell = bgl_grid_at(ctx->grid, pos.row, pos.col);
    bool* visited = ctx->visited + pos.row * ctx->grid->cols + pos.col;
    BglPath* path = &ctx->currentPrefix.path;
    if (!cell || *visited || path->length >= BGL_PATH_MAX_LENGTH) {
        return true;
    }

    // find next trie node using letters in cell
    size_t letterCount = 0;
    const BglTrieNode* child = trie_follow_cell(node, cell, &letterCount);
    if (!child) {
        return true;
    }

    // extend the prefix with this cell
    const size_t savedWordLength = ctx->wordLength;
    memcpy(ctx->currentPrefix.word + ctx->wordLength, cell->letters, letterCount);
    ctx->wordLength += letterCount;
    ctx->currentPrefix.word[ctx->wordLength] = '\0';
    path->positions[path->length] = pos;
    path->length++;
    *visited = true;

    bool keepGoing = report_word(ctx, child);

    if (keepGoing) {
        BglPos neighbors[BGL_GRID_NEIGHBOR_COUNT];
        const int neighborCount = bgl_grid_neighbors(ctx->grid, pos, neighbors);

        for (int i = 0; keepGoing && i < neighborCount; i++) {
            keepGoing = solve_from(ctx, neighbors[i], child->child);
        }
    }

    // restore the prefix
    *visited = false;
    path->length--;
    ctx->wordLength = savedWordLength;
    ctx->currentPrefix.word[ctx->wordLength] = '\0';

    return keepGoing;
}

static bool collect_word(const BglFoundWord* word, void* userData) {
    BglCollectCtx* collect = userData;

    if (!bgl_vec_push_back(collect->wordList, (void*)word)) {
        BGL_LOG_E("failed to push back word in word list");
        collect->failed = true;
        return false;
    }

    return true;
}

