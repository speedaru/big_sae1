#include <boggle/solver.h>
#include <memory.h>

#include <boggle/alloc.h>
#include <boggle/log.h>
#include "trie.h"
#include <boggle/validator.h>

#define WORD_LIST_INITIAL_CAPACITY 16
#define WORD_LIST_GROWTH_FACTOR 2.f

// TODO: replace word_list to use BglVector

// grid/wordList never change so they're bundled here
typedef struct {
    const BglGrid* grid;
    BglWordList* wordList;
} BglSolveContext;

static void found_word_add_letter(BglFoundWord* word, BglPos pos, char letter);

static bool word_list_needs_grow(const BglWordList* wl);

/**
 * @return new pointer to BglWordList::items, NULL if failed to realloc
 */
static BglFoundWord* word_list_grow(BglWordList* wl);

static bool path_contains_pos(const BglPath* path, BglPos pos);

/**
 * @brief tries to use the letter at pos as the next letter following node.
 * on success, fills outPrefix with prefix extended by pos's letter, pushes
 * the completed word to ctx->wordList if it's a full word, and returns the
 * trie node reached.
 * @return the trie node reached, or NULL if pos's letter isn't a valid next
 * letter from node (outPrefix is left untouched in that case)
 */
static const BglTrieNode* try_consume_cell(const BglSolveContext* ctx, BglPos pos, const BglTrieNode* node, const BglFoundWord* prefix, BglFoundWord* outPrefix);

static void solve_words(const BglSolveContext* ctx, BglPos pos, const BglTrieNode* node, const BglFoundWord* prefix);


BglWordList* bgl_solve(const BglGrid* grid, const BglDictionary* dict) {
    BglWordList* wordList = bgl_word_list_create(WORD_LIST_INITIAL_CAPACITY);

    const BglTrie* trie = bgl_dict_get_trie(dict);
    BglSolveContext ctx = { .grid = grid, .wordList = wordList };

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

BglWordList* bgl_word_list_create(size_t capacity) {
    BglWordList* wordList = (BglWordList*)BGL_MALLOC(sizeof(BglWordList));
    if (!wordList) {
        BGL_LOG_E("failed to allocate %zu bytes for word list", sizeof(BglWordList));
        return NULL;
    }

    memset(wordList, 0, sizeof(BglWordList));

    BglFoundWord* items = (BglFoundWord*)BGL_MALLOC(sizeof(BglFoundWord) * capacity);
    if (!items) {
        BGL_LOG_E("failed to allocate %zu bytes for word list", sizeof(BglFoundWord) * capacity);
        BGL_FREE(wordList);
        return NULL;
    }

    wordList->items = items;
    wordList->size = 0;
    wordList->capacity = capacity;

    return wordList;
}

void bgl_word_list_destroy(BglWordList* list) {
    BGL_FREE(list->items);
    list->items = NULL;
    list->capacity = 0;
    list->size = 0;
}

BglFoundWord* bgl_word_list_push_back(BglWordList* wl, const BglFoundWord* word) {
    if (word_list_needs_grow(wl)) {
        // grow items
        if (!word_list_grow(wl)) {
            return NULL; // failed to grow
        }
    }

    // insert last item and increase size
    BglFoundWord* slot = wl->items + wl->size;
    *slot = *word;
    wl->size++;

    return slot;
}

static void found_word_add_letter(BglFoundWord* word, BglPos pos, char letter) {
    size_t prevLen = word->path.length;
    word->word[prevLen] = letter;
    word->path.positions[prevLen] = pos;
    word->path.length++;
}

static bool word_list_needs_grow(const BglWordList* wl) {
    return wl->size >= wl->capacity;
}

static BglFoundWord* word_list_grow(BglWordList* wl) {
    size_t newCapacity = wl->capacity * WORD_LIST_GROWTH_FACTOR;

    BglFoundWord* newItems = BGL_REALLOC(wl->items, sizeof(BglFoundWord) * newCapacity);
    if (!newItems) {
        BGL_LOG_E("failed to allocate %zu bytes for new items in word list", newCapacity);
        return NULL;
    }

    // update members
    wl->capacity = newCapacity;
    wl->items = newItems;

    return wl->items;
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
    char letter = bgl_grid_at(ctx->grid, pos.row, pos.col);

    // check if letter exists in trie children
    int letterIdx = bgl_trie_calc_letter_idx(letter);
    if (letterIdx < 0) {
        // not a letter
        return NULL;
    }

    const BglTrieNode* child = node->children[letterIdx];
    if (!child) {
        // letter doesn't form a valid prefix
        return NULL;
    }

    // current letter forms a valid prefix so make a copy of previous prefix and add current letter
    memcpy(outPrefix, prefix, sizeof(BglFoundWord));
    found_word_add_letter(outPrefix, pos, letter);

    // check if current cell forms a word
    if (child->is_word) {
        // add current word to word list since it's a complete word
        BglFoundWord* slot = bgl_word_list_push_back(ctx->wordList, outPrefix);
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
