#ifndef BGL_VALIDATOR_H
#define BGL_VALIDATOR_H

#include <stdbool.h>

#include <boggle/export.h>
#include <boggle/grid.h>
#include <boggle/dictionary.h>

/* checks if a word can be spelled out on grid via a connected,
 * non-repeating path AND exists in dict. if out_path is not NULL and
 * the word is valid, it is filled with the path found */
BGL_API bool bgl_validate_word(const BglGrid* grid, const BglDictionary* dict, const char* word, BglPath* out_path);

BGL_API bool bgl_grid_find_word(const BglGrid* grid, const char* word, BglPath* out_path);

#endif /* BGL_VALIDATOR_H */
