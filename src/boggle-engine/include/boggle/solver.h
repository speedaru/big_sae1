#ifndef BOGGLE_SOLVER_H
#define BOGGLE_SOLVER_H

#include <stddef.h>

#include "boggle/export.h"
#include "boggle/grid.h"
#include "boggle/dictionary.h"

#ifdef __cplusplus
extern "C" {
#endif

/* One word found while exhaustively solving a grid. */
typedef struct {
    char *word;
    double weight;
    BogglePath path;
} BoggleFoundWord;

/* Growable collection of BoggleFoundWord, owned and freed as a unit. */
typedef struct {
    BoggleFoundWord *items;
    size_t count;
    size_t capacity;
} BoggleWordList;

/* Exhaustively finds every word in `dict` reachable by a valid path on
 * `grid` (module L1.3: "Recherche des solutions d'une matrice"). */
BOGGLE_API BoggleWordList *boggle_solve(const BoggleGrid *grid, const BoggleDictionary *dict);

BOGGLE_API void boggle_word_list_destroy(BoggleWordList *list);

#ifdef __cplusplus
}
#endif

#endif /* BOGGLE_SOLVER_H */
