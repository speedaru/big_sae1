#ifndef BGL_SOLVER_H
#define BGL_SOLVER_H

#include <stdbool.h>
#include <stddef.h>

#include <boggle/export.h>
#include <boggle/grid.h>
#include <boggle/dictionary.h>
#include <boggle/vector.h>

// one word found while solving a grid
typedef struct {
    char word[BGL_WORD_MAX_LEN + 1]; // uppercase, null terminated
    double weight; // word's dictionary weight
    BglPath path;
} BglFoundWord;

/**
 * @brief called once per found word, word is only valid during the call
 * @return false to stop the search
 */
typedef bool (*BglSolveCallback)(const BglFoundWord* word, void* userData);

/**
 * @brief calls callback on every word of at least min_length letters, each word once, in traversal order
 * @return false only on error
 */
BGL_API bool bgl_solve_for_each(const BglGrid* grid, const BglDictionary* dict, size_t min_length, BglSolveCallback callback, void* userData);

/**
 * @brief deduped words collected in a vector of BglFoundWord
 * @return invalid vector on error
 */
BGL_API BglVector bgl_solve(const BglGrid* grid, const BglDictionary* dict, size_t min_length);

#endif /* BGL_SOLVER_H */
