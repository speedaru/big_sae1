#include <boggle/solver.h>
#include <string.h>

#include <boggle/alloc.h>
#include <boggle/log.h>
#include "dictionary_cells.h"

#define WORD_LIST_INITIAL_CAPACITY 16
#define SEEN_LIST_INITIAL_CAPACITY 16

typedef struct {
    const BglGrid* grid;
    const BglDictionary* dict;
    size_t minLength;
    BglSolveCallback callback;
    void* userData;

    BglFoundWord currentPrefix; // shared between recursive calls
    size_t wordLength;
    bool* visited; // a cell is visited if its in currentPrefix.path

    BglVector seen; // dedup already found words, vector of the int32_t indices of their terminator cells
    bool failed; // allocation or dictionary read error
} BglSolveContext;

typedef struct {
    BglVector* wordList;
    bool failed;
} BglCollectCtx;

/**
 * @brief walks the letters of cell from the list at head, out_last receives the cell of the last letter
 * outLetterCount receives the number of letters of the cell
 * @return false if they're not a prefix or on a read error (then ctx->failed is set)
 */
static bool dict_follow_cell(BglSolveContext* ctx, int32_t head, const BglLetter* cell, BglLexCell* out_last, size_t* outLetterCount);

// list is the list after the current prefix, returns false if the search should stop
static bool report_word(BglSolveContext* ctx, int32_t list);

// list is the list after the current prefix, returns false if the search should stop
static bool solve_from(BglSolveContext* ctx, BglPos pos, int32_t list);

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
    ctx.dict = dict;
    ctx.minLength = min_length;
    ctx.callback = callback;
    ctx.userData = userData;

    // initialize lists
    ctx.visited = BGL_CALLOC((size_t)grid->rows * (size_t)grid->cols, sizeof(bool));
    ctx.seen = bgl_vec_create(sizeof(int32_t), SEEN_LIST_INITIAL_CAPACITY);
    if (!ctx.visited || !bgl_vec_valid(&ctx.seen)) {
        BGL_LOG_E("failed to allocate solver state");
        BGL_FREE(ctx.visited);
        if (bgl_vec_valid(&ctx.seen)) {
            bgl_vec_destroy(&ctx.seen);
        }
        return false;
    }

    const int32_t firstList = bgl_dict_first_list(dict);

    // start a word from every cell of the grid
    for (int row = 0; row < grid->rows; row++) {
        for (int col = 0; col < grid->cols; col++) {
            BglPos pos = { row, col };
            if (!solve_from(&ctx, pos, firstList)) {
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


static bool dict_follow_cell(BglSolveContext* ctx, int32_t head, const BglLetter* cell, BglLexCell* out_last, size_t* outLetterCount) {
    int32_t list = head;
    size_t count = 0;

    for (const char* it = cell->letters; *it; it++) {
        int32_t idx;
        if (!bgl_dict_find_in_list(ctx->dict, list, *it, &idx, out_last)) {
            ctx->failed = true;
            return false;
        }
        if (idx == BGL_LEX_NONE) {
            return false;
        }

        list = out_last->child;
        count++;
    }

    *outLetterCount = count;
    return count > 0;
}

static bool report_word(BglSolveContext* ctx, int32_t list) {
    if (ctx->wordLength < ctx->minLength) {
        return true;
    }

    int32_t terminatorIdx;
    BglLexCell terminator;
    if (!bgl_dict_find_in_list(ctx->dict, list, '\0', &terminatorIdx, &terminator)) {
        ctx->failed = true;
        return false;
    }
    if (terminatorIdx == BGL_LEX_NONE) {
        return true;
    }

    // dedup, dont report words that were already reported
    if (bgl_vec_find(&ctx->seen, &terminatorIdx, bgl_vec_cmp_bytes)) {
        return true;
    }

    // remember visited word
    if (!bgl_vec_push_back(&ctx->seen, &terminatorIdx)) {
        BGL_LOG_E("failed to remember found word");
        ctx->failed = true;
        return false;
    }

    ctx->currentPrefix.weight = terminator.weight;
    return ctx->callback(&ctx->currentPrefix, ctx->userData);
}

static bool solve_from(BglSolveContext* ctx, BglPos pos, int32_t list) {
    const BglLetter* cell = bgl_grid_at(ctx->grid, pos.row, pos.col);
    bool* visited = ctx->visited + pos.row * ctx->grid->cols + pos.col;
    BglPath* path = &ctx->currentPrefix.path;
    if (!cell || *visited || path->length >= BGL_PATH_MAX_LENGTH) {
        return true;
    }

    // find the cell of the last letter of this grid cell
    size_t letterCount = 0;
    BglLexCell last;
    if (!dict_follow_cell(ctx, list, cell, &last, &letterCount)) {
        return !ctx->failed;
    }

    // extend the prefix with this cell
    const size_t savedWordLength = ctx->wordLength;
    memcpy(ctx->currentPrefix.word + ctx->wordLength, cell->letters, letterCount);
    ctx->wordLength += letterCount;
    ctx->currentPrefix.word[ctx->wordLength] = '\0';
    path->positions[path->length] = pos;
    path->length++;
    *visited = true;

    bool keepGoing = report_word(ctx, last.child);

    if (keepGoing) {
        BglPos neighbors[BGL_GRID_NEIGHBOR_COUNT];
        const int neighborCount = bgl_grid_neighbors(ctx->grid, pos, neighbors);

        for (int i = 0; keepGoing && i < neighborCount; i++) {
            keepGoing = solve_from(ctx, neighbors[i], last.child);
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

