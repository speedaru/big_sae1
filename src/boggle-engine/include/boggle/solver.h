#ifndef BGL_SOLVER_H
#define BGL_SOLVER_H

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

// finds every word of at least min_length letters in dict reachable by a valid path on grid, each word once
BGL_API BglVector bgl_solve(const BglGrid* grid, const BglDictionary* dict, size_t min_length);

#endif /* BGL_SOLVER_H */
