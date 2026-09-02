#ifndef BGL_SOLVER_H
#define BGL_SOLVER_H

#include <stddef.h>

#include "boggle/export.h"
#include "boggle/grid.h"
#include "boggle/dictionary.h"

#ifdef __cplusplus
extern "C" {
#endif

/* One word found while exhaustively solving a grid. */
typedef struct {
    char* word;
    double weight;
    BglPath path;
} BglFoundWord;

/* Growable collection of BglFoundWord, owned and freed as a unit. */
typedef struct {
    BglFoundWord* items;
    size_t count;
    size_t capacity;
} BglWordList;

/* Exhaustively finds every word in `dict` reachable by a valid path on
 * `grid` (module L1.3: "Recherche des solutions d'une matrice"). */
BGL_API BglWordList* bgl_solve(const BglGrid* grid, const BglDictionary* dict);

BGL_API void bgl_word_list_destroy(BglWordList* list);

#ifdef __cplusplus
}
#endif

#endif /* BGL_SOLVER_H */
