#ifndef BGL_LEX_H
#define BGL_LEX_H

#include <stdbool.h>

#include <boggle/export.h>
#include "trie.h"

/**
 * @brief writes the trie to a .lex file: BglLexHeader followed by an array of BglLexCell
 * cells are numbered in prefix order (root = 0), child and sibling are cell indices, -1 means none
 * @return true on success
 */
BGL_API bool bgl_lex_save(const BglTrie* trie, const char* path);

/**
 * @brief reads a .lex file into trie, which must be freshly created (and still be destroyed by the caller on failure)
 * the file is fully validated, a corrupted file gives false instead of a crash
 * @return true on success
 */
BGL_API bool bgl_lex_load(BglTrie* trie, const char* path);

#endif /* BGL_LEX_H */
