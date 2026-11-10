#ifndef BGL_LEX_H
#define BGL_LEX_H

#include <stdbool.h>

#include <boggle/export.h>
#include "trie.h"

// writes the trie to a .lex file
BGL_API bool bgl_lex_save(const BglTrie* trie, const char* path);

// reads a .lex file into trie
BGL_API bool bgl_lex_load(BglTrie* trie, const char* path);

#endif /* BGL_LEX_H */
