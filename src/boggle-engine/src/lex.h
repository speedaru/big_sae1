#ifndef BGL_LEX_H
#define BGL_LEX_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <boggle/export.h>
#include "trie.h"

// writes the trie to a .lex file
BGL_API bool bgl_lex_save(const BglTrie* trie, const char* path);

// reads a .lex file into trie
BGL_API bool bgl_lex_load(BglTrie* trie, const char* path);

// reads the header of an open .lex file and checks it against the file size
BGL_API bool bgl_lex_read_header(FILE* file, BglLexHeader* out_header);

// true if cell idx has valid links and a valid letter
BGL_API bool bgl_lex_cell_valid(const BglLexHeader* header, int32_t idx, const BglLexCell* cell);

#endif /* BGL_LEX_H */
