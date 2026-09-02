#ifndef BOGGLE_VALIDATOR_H
#define BOGGLE_VALIDATOR_H

#include <stdbool.h>

#include "boggle/export.h"
#include "boggle/grid.h"
#include "boggle/dictionary.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Checks whether `word` can be spelled out on `grid` via an 8-connected,
 * non-repeating path AND exists in `dict`. If `out_path` is non-NULL and
 * the word is valid, it is filled with the path found (caller then owns
 * it and must release it with boggle_path_destroy). */
BOGGLE_API bool boggle_validate_word(
    const BoggleGrid *grid,
    const BoggleDictionary *dict,
    const char *word,
    BogglePath *out_path
);

#ifdef __cplusplus
}
#endif

#endif /* BOGGLE_VALIDATOR_H */
