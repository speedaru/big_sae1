#ifndef BGL_SOLVER_H
#define BGL_SOLVER_H

#include <stddef.h>

#include <boggle/export.h>
#include <boggle/grid.h>
#include <boggle/dictionary.h>

// one word found while solving a grid
typedef struct {
    char word[BGL_PATH_MAX_LENGTH];
    double weight; // word's dictionary weight
    BglPath path;
} BglFoundWord;

// dynamic array of BglFoundWord
typedef struct {
    BglFoundWord* items;
    size_t size;
    size_t capacity;
} BglWordList;

// finds every word in dict reachable by a valid path on grid
BGL_API BglWordList* bgl_solve(const BglGrid* grid, const BglDictionary* dict);

BGL_API BglWordList* bgl_word_list_create(size_t capacity);

BGL_API void bgl_word_list_destroy(BglWordList* list);

BGL_API BglFoundWord* bgl_word_list_push_back(BglWordList* wl, const BglFoundWord* word);

#endif /* BGL_SOLVER_H */
