#ifndef BGL_DICTIONARY_CELLS_H
#define BGL_DICTIONARY_CELLS_H

#include <stdbool.h>
#include <stdint.h>

#include <boggle/dictionary.h>
#include "trie.h"

// internal cell access for solver.c, not part of the public API

// index of the first cell of the list of first letters, BGL_LEX_NONE if the dictionary is empty
int32_t bgl_dict_first_list(const BglDictionary* dict);

// looks for letter in the list that starts at head, out_idx is BGL_LEX_NONE if not found
// returns false on a read error or a corrupted cell
bool bgl_dict_find_in_list(const BglDictionary* dict, int32_t head, char letter, int32_t* out_idx, BglLexCell* out_cell);

#endif /* BGL_DICTIONARY_CELLS_H */
